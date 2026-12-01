// E22 LoRa Receiver - приём и расшифровка данных
#include "e22_driver.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

// Простая реализация расшифровки (должна совпадать с TX)
class SimpleCipher {
public:
    static std::string decrypt(const std::vector<uint8_t>& data) {
        std::vector<uint8_t> decrypted = data;
        // XOR расшифровка
        for (auto& byte : decrypted) {
            byte ^= 0x5A;
        }
        return std::string(decrypted.begin(), decrypted.end());
    }
};

int main() {
    std::cout << "=== E22 LoRa Receiver ===" << std::endl;
    std::cout << "Настройки:" << std::endl;

    // Настройки E22
    std::string com_port = "COM4";  // ИЗМЕНИТЬ НА ВАШ КОМ-ПОРТ!
    uint8_t channel = 1;

    std::cout << "  COM-порт: " << com_port << std::endl;
    std::cout << "  Канал: " << (int)channel << std::endl;
    std::cout << std::endl;

    // Инициализация драйвера
    E22Driver driver;
    if (!driver.init(com_port, E22Speed::B9600)) {
        std::cerr << "Ошибка инициализации E22!" << std::endl;
        return 1;
    }

    std::cout << "E22 инициализирован. Приём..." << std::endl;
    std::cout << "Нажмите Ctrl+C для выхода." << std::endl;
    std::cout << std::endl;

    while (true) {
        std::cout << "Ожидание данных..." << std::endl;
        auto data = driver.receive();

        if (!data.empty()) {
            std::cout << "Получено " << data.size() << " байт" << std::endl;
            
            // Дешифрование
            std::string text = SimpleCipher::decrypt(data);
            std::cout << "[ПОЛУЧЕНО] " << text << std::endl;
            std::cout << std::endl;
        }

        // Небольшая пауза перед следующим циклом
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    driver.close();
    return 0;
}
