#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <windows.h>

// ============================================================
// E22 LoRa Module Driver (UART half-duplex)
// ============================================================

enum class E22Speed {
    B9600 = 0,
    B19200 = 1,
    B38400 = 2,
    B57600 = 3,
    B115200 = 4
};

enum class E22Power {
    POWER_20DBM = 0,  // E22-400T30D
    POWER_27DBM = 1   // E22-900T30D
};

struct E22Config {
    std::string address;      // Адрес (3 байта, hex)
    uint8_t channel;          // Канал (0-23)
    E22Speed baud_rate;
    E22Power power;
    uint16_t sp_interval;     // Скорость передачи пакетов (мс)
    uint8_t option_byte_3;    // 0=Full duplex, 1=Half duplex
};

class E22Driver {
public:
    E22Driver();
    ~E22Driver();

    // Инициализация UART
    bool init(const std::string& com_port, E22Speed speed);
    void close();

    // Управление направлением (half-duplex)
    void set_transmit(bool tx);
    void set_receive();

    // Отправка данных
    bool send(const std::vector<uint8_t>& data,
              const std::string& dst_addr,
              uint8_t channel);

    // Приём данных
    std::vector<uint8_t> receive();

    // Настройка модуля (через AT-команды)
    bool configure(const E22Config& config);

    // Чтение версии прошивки
    std::string get_firmware_version();

    // Статус соединения
    bool is_connected() const { return h_port != INVALID_HANDLE_VALUE; }

private:
    HANDLE h_port;
    int tx_en_pin;

    bool send_command(const std::string& cmd, std::string& response, int timeout_ms = 100);
    bool set_drs_mode(bool mode); // true = DRS mode (sleep), false = normal
};
