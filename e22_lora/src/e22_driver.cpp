#include "e22_driver.h"
#include <iostream>
#include <sstream>
#include <iomanip>

// PIN definitions (Virtual COM port control)
#define TX_EN_PIN 4  // USB-to-UART pin (RTS pin on FTDI)

E22Driver::E22Driver() : h_port(nullptr), tx_en_pin(TX_EN_PIN) {}

E22Driver::~E22Driver() {
    close();
}

bool E22Driver::init(const std::string& com_port, E22Speed speed) {
    // Открываем COM-порт
    std::string port = "\\\\.\\" + com_port;
    h_port = CreateFileA(port.c_str(),
                         GENERIC_READ | GENERIC_WRITE,
                         0, nullptr, OPEN_EXISTING, 0, nullptr);
    
    if (h_port == INVALID_HANDLE_VALUE) {
        std::cerr << "Ошибка открытия порта " << com_port << std::endl;
        return false;
    }

    // Настройки порта
    DCB dcb = {0};
    dcb.DCBlength = sizeof(DCB);
    GetCommState(h_port, &dcb);

    dcb.BaudRate = 9600; // Стандартная скорость E22
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;

    switch (speed) {
        case E22Speed::B9600: dcb.BaudRate = 9600; break;
        case E22Speed::B19200: dcb.BaudRate = 19200; break;
        case E22Speed::B38400: dcb.BaudRate = 38400; break;
        case E22Speed::B57600: dcb.BaudRate = 57600; break;
        case E22Speed::B115200: dcb.BaudRate = 115200; break;
    }

    if (!SetCommState(h_port, &dcb)) {
        std::cerr << "Ошибка настройки порта" << std::endl;
        close();
        return false;
    }

    // Таймауты чтения
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = 10;
    timeouts.ReadTotalTimeoutConstant = 100;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 100;
    timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(h_port, &timeouts)) {
        std::cerr << "Ошибка таймаутов" << std::endl;
        close();
        return false;
    }

    // Очищаем буферы
    PurgeComm(h_port, PURGE_TXCLEAR | PURGE_RXCLEAR);

    std::cout << "[E22] Инициализация: " << com_port << " @" << dcb.BaudRate << " baud" << std::endl;
    return true;
}

void E22Driver::close() {
    if (h_port && h_port != INVALID_HANDLE_VALUE) {
        set_receive();
        CloseHandle(h_port);
        h_port = nullptr;
    }
}

void E22Driver::set_transmit(bool tx) {
    // Управление через RTS пин (для half-duplex)
    // RTS = TRUE → TX, RTS = FALSE → RX
    if (h_port && h_port != INVALID_HANDLE_VALUE) {
        EscapeCommFunction(h_port, tx ? SETRTS : CLRRTS);
    }
}

std::vector<uint8_t> E22Driver::receive() {
    std::vector<uint8_t> buffer;
    if (!h_port || h_port == INVALID_HANDLE_VALUE) return buffer;

    set_receive();

    char read_buf[1024];
    DWORD bytes_read = 0;

    if (ReadFile(h_port, read_buf, sizeof(read_buf), &bytes_read, nullptr)) {
        buffer.assign(read_buf, read_buf + bytes_read);
    }

    return buffer;
}

bool E22Driver::send(const std::vector<uint8_t>& data,
                     const std::string& dst_addr,
                     uint8_t channel) {
    if (!h_port || h_port == INVALID_HANDLE_VALUE) return false;
    if (data.empty()) return true;

    set_transmit(true);

    // Формируем пакет E22: [адрес (3 байта)] [канал] [данные]
    std::vector<uint8_t> packet;
    for (int i = 0; i < 3 && i < dst_addr.size(); i++) {
        packet.push_back((uint8_t)dst_addr[i]);
    }
    packet.push_back((uint8_t)channel);
    packet.insert(packet.end(), data.begin(), data.end());

    DWORD bytes_written = 0;
    bool success = WriteFile(h_port, packet.data(), packet.size(), &bytes_written, nullptr);

    // Возвращаем в режим приёма
    Sleep(10); // Задержка для завершения передачи
    set_transmit(false);

    return success && bytes_written == packet.size();
}

bool E22Driver::send_command(const std::string& cmd, std::string& response, int timeout_ms) {
    if (!h_port || h_port == INVALID_HANDLE_VALUE) return false;

    set_transmit(true);

    DWORD bytes_written = 0;
    WriteFile(h_port, cmd.data(), cmd.size(), &bytes_written, nullptr);

    set_transmit(false);
    Sleep(timeout_ms);

    // Читаем ответ
    char read_buf[256];
    DWORD bytes_read = 0;
    ReadFile(h_port, read_buf, sizeof(read_buf) - 1, &bytes_read, nullptr);
    read_buf[bytes_read] = 0;
    response = std::string(read_buf, bytes_read);

    return bytes_read > 0;
}

bool E22Driver::configure(const E22Config& config) {
    // Отправка AT-команд для настройки E22
    // Для E22 используется режим DRS (Data Rate Switch) для half-duplex
    
    // Переходим в режим настройки
    set_transmit(true);
    Sleep(10);
    
    // AT+ADDR - установка адреса
    std::string addr_cmd = "AT+ADDR=" + config.address + "\r\n";
    std::string response;
    send_command(addr_cmd, response);

    // AT+CH - установка канала
    std::stringstream ch_ss;
    ch_ss << "AT+CH=" << static_cast<int>(config.channel) << "\r\n";
    send_command(ch_ss.str(), response);

    // AT+SP - скорость передачи
    std::stringstream sp_ss;
    sp_ss << "AT+SP=" << config.sp_interval << "\r\n";
    send_command(sp_ss.str(), response);

    set_receive();
    Sleep(100);

    // Применяем настройки
    std::string apply_cmd = "AT+APPLY\r\n";
    send_command(apply_cmd, response);

    std::cout << "[E22] Настройка применена" << std::endl;
    return true;
}

std::string E22Driver::get_firmware_version() {
    std::string response;
    send_command("AT+VER\r\n", response, 200);
    return response;
}
