// E22 LoRa Transmitter - отправка зашифрованных данных
#include "e22_driver.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

// Простая реализация шифрования (в продакшене подключить crypto_project/include/*)
class SimpleCipher {
public:
    static std::vector<uint8_t> encrypt(const std::string& text) {
        std::vector<uint8_t> data(text.begin(), text.end());
        // XOR шифрование (для демонстрации)
        for (auto& byte : data) {
            byte ^= 0x5A; // Простой ключ
        }
        return data;
    }
};

int main() {
    std::cout << "=== E22 LoRa Transmitter ===" << std::endl;
    std::cout << "Настройки:" << std::endl;

    // Настройки E22
    std::string com_port = "COM3";  // ИЗМЕНИТЬ НА ВАШ КОМ-ПОРТ!
    std::string dst_addr = "FF";     // Адрес получателя (3 байта hex)
    uint8_t channel = 1;

    std::cout << "  COM-порт: " << com_port << std::endl;
    std::cout << "  Адрес получателя: " << dst_addr << std::endl;
    std::cout << "  Канал: " << (int)channel << std::endl;
    std::cout << std::endl;

    // Инициализация драйвера
    E22Driver driver;
    if (!driver.init(com_port, E22Speed::B9600)) {
        std::cerr << "Ошибка инициализации E22!" << std::endl;
        return 1;
    }

    std::cout << "E22 инициализирован. Отправка..." << std::endl;
    std::cout << "Введите текст (пустая строка для выхода):" << std::endl;

    while (true) {
        std::string text;
        std::cout << "> ";
        std::getline(std::cin, text);

        if (text.empty()) break;

        std::cout << "Шифрование..." << std::endl;
        auto encrypted = SimpleCipher::encrypt(text);

        std::cout << "Отправка " << encrypted.size() << " байт..." << std::endl;
        if (driver.send(encrypted, dst_addr, channel)) {
            std::cout << "Отправлено успешно!" << std::endl;
        } else {
            std::cerr << "Ошибка отправки!" << std::endl;
        }

        std::cout << std::endl;
    }

    driver.close();
    std::cout << "Завершение работы." << std::endl;
    return 0;
}
