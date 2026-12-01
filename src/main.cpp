// ============================================================
// Crypto Radio - Server and Receiver with separate terminal windows
// ============================================================
#include "shared.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <process.h>
#include <fstream>
#include <ctime>
#include <thread>

// Обёртка для вывода
inline void cout_u(const std::string& s) { std::cout << s; }

// ============================================================
// Console UI
// ============================================================
class ConsoleUI {
public:
    void showHeader() {
        cout_u("\n");
        cout_u("============================================================\n");
        cout_u("     МОДУЛЬ ШИФРОВАНИЯ-ДЕШИФРОВАНИЯ РАДИОКАНАЛА\n");
        cout_u("     ChaCha20 + ГОСТ Кузнечик + LZ77\n");
        cout_u("     Демонстрация с эмуляцией радиоканала\n");
        cout_u("============================================================\n\n");
    }

    int showMainMenu() {
        showHeader();
        cout_u("Выберите действие:\n\n");
        cout_u("  1. Запустить эмуляцию\n");
        cout_u("  2. Тест с настройками\n");
        cout_u("  0. Выход\n\n");
        cout_u("Ваш выбор: ");

        int choice;
        std::cin >> choice;
        std::cin.ignore(10000, '\n');
        return choice;
    }

    int showEmulationMenu() {
        cout_u("\n--- ЗАПУСК ЭМУЛЯЦИИ ---\n\n");
        cout_u("  1. Отправить сигнал\n");
        cout_u("  0. Назад в главное меню\n\n");
        cout_u("Ваш выбор: ");

        int choice;
        std::cin >> choice;
        std::cin.ignore(10000, '\n');
        return choice;
    }

    std::string getInput(const std::string& prompt) {
        cout_u(prompt);
        std::string input;
        std::getline(std::cin, input);
        return input;
    }

    std::string getDroneCommand() {
        cout_u("\n--- КОМАНДЫ ДЛЯ БПЛА ---\n\n");
        cout_u("Доступные команды:\n");
        cout_u("  forward <N>  - движение вперёд на N метров\n");
        cout_u("  back <N>     - движение назад на N метров\n");
        cout_u("  left <N>     - поворот налево на N градусов\n");
        cout_u("  right <N>    - поворот направо на N градусов\n");
        cout_u("  up <N>       - набор высоты N метров\n");
        cout_u("  down <N>     - снижение на N метров\n");
        cout_u("  hover        - зависание на месте\n");
        cout_u("  land         - посадка\n");
        cout_u("  takeoff      - взлёт\n\n");
        cout_u("Введите команду: ");
        return getInput("");
    }

    bool showNoiseConfigMenu() {
        cout_u("\nНастройки канала:\n\n");
        cout_u("  1. Без помех (идеальный канал)\n");
        cout_u("  2. Слабые помехи\n");
        cout_u("  3. Средние помехи\n");
        cout_u("  4. Сильные помехи\n");
        cout_u("  5. Свой настройки\n");
        cout_u("  0. Назад\n\n");
        cout_u("Ваш выбор: ");

        int choice;
        std::cin >> choice;
        std::cin.ignore(10000, '\n');

        switch (choice) {
            case 1: return false;
            case 2: case 3: case 4: return true;
            case 5: return true;
            default: return false;
        }
    }

    ChannelConfig getNoiseConfig() {
        ChannelConfig config;
        cout_u("\nНастройка помех:\n");

        cout_u("Тип помехи:\n");
        cout_u("  1. Без помех\n");
        cout_u("  2. Гауссов белый шум\n");
        cout_u("  3. Импульсные помехи\n");
        cout_u("  4. Пакетные помехи\n");
        cout_u("  5. Интерференция\n");
        cout_u("  6. Затухание сигнала\n");
        cout_u("Выбор: ");
        int noiseChoice;
        std::cin >> noiseChoice;
        std::cin.ignore(10000, '\n');

        switch (noiseChoice) {
            case 1: config.noise_type = NoiseType::NONE; break;
            case 2: config.noise_type = NoiseType::GAUSSIAN; break;
            case 3: config.noise_type = NoiseType::IMPULSE; break;
            case 4: config.noise_type = NoiseType::BURST; break;
            case 5: config.noise_type = NoiseType::INTERFERENCE; break;
            case 6: config.noise_type = NoiseType::ATTENUATION; break;
            default: config.noise_type = NoiseType::NONE; break;
        }

        cout_u("Сила помехи (0-100): ");
        int strength;
        std::cin >> strength;
        std::cin.ignore(10000, '\n');
        config.noise_strength = std::max(0.0f, std::min(1.0f, strength / 100.0f));

        cout_u("Потеря пакетов (0-100): ");
        int loss;
        std::cin >> loss;
        std::cin.ignore(10000, '\n');
        config.packet_loss_rate = std::max(0.0f, std::min(1.0f, loss / 100.0f));

        cout_u("Задержка (мс): ");
        std::cin >> config.latency_ms;
        std::cin.ignore(10000, '\n');

        cout_u("Джиттер (мс): ");
        std::cin >> config.jitter_ms;
        std::cin.ignore(10000, '\n');

        return config;
    }

    ChannelConfig getPresetNoiseConfig(int preset) {
        ChannelConfig config;
        switch (preset) {
            case 2: // Слабые
                config.noise_type = NoiseType::GAUSSIAN;
                config.noise_strength = 0.1f;
                config.packet_loss_rate = 0.02f;
                config.latency_ms = 50;
                config.jitter_ms = 10;
                break;
            case 3: // Средние
                config.noise_type = NoiseType::BURST;
                config.noise_strength = 0.3f;
                config.packet_loss_rate = 0.1f;
                config.latency_ms = 150;
                config.jitter_ms = 30;
                break;
            case 4: // Сильные
                config.noise_type = NoiseType::BURST;
                config.noise_strength = 0.7f;
                config.packet_loss_rate = 0.25f;
                config.latency_ms = 500;
                config.jitter_ms = 100;
                break;
            default:
                config.noise_type = NoiseType::NONE;
                break;
        }
        return config;
    }

    void showResults(const RadioChannel::ChannelStats& stats,
                     size_t original_size, size_t final_size, DataType type) {
        cout_u("\n============================================================\n");
        cout_u("                    РЕЗУЛЬТАТЫ\n");
        cout_u("============================================================\n");

        std::string type_name;
        switch (type) {
            case DataType::FILE_DATA:    type_name = "Файл"; break;
            case DataType::IMAGE:        type_name = "Изображение"; break;
            case DataType::AUDIO:        type_name = "Аудио"; break;
            case DataType::DRONE_SIGNAL: type_name = "Сигнал БПЛА"; break;
            case DataType::SIMPLE_SIGNAL:type_name = "Простой сигнал"; break;
        }

        cout_u("  Тип данных: " + type_name + "\n");
        cout_u("  Размер отправленных данных: " + std::to_string(original_size) + " байт\n");
        cout_u("  Размер полученных данных: " + std::to_string(final_size) + " байт\n");
        cout_u("  Полная целостность: " + std::string(original_size == final_size ? "ДА" : "НЕТ") + "\n");
        cout_u("------------------------------------------------------------\n");
        cout_u("  Статистика радиоканала:\n");
        cout_u("    Передано пакетов: " + std::to_string(stats.packets_sent) + "\n");
        cout_u("    Получено: " + std::to_string(stats.packets_received) + "\n");
        cout_u("    Потеряно: " + std::to_string(stats.packets_lost) + "\n");
        cout_u("    Бит с ошибкой: " + std::to_string(stats.bits_flipped) + "\n");
        cout_u("============================================================\n\n");
    }
};

// ============================================================
// Create sample test data
// ============================================================
static std::vector<uint8_t> createSampleData(DataType type,
                                              const std::string& custom_input) {
    std::vector<uint8_t> data;

    switch (type) {
        case DataType::DRONE_SIGNAL: {
            std::string cmd = custom_input.empty() ? "forward 10" : custom_input;
            data.insert(data.end(), cmd.begin(), cmd.end());
            data.push_back(0x00);
            data.push_back(0x01);
            uint8_t checksum = 0;
            for (auto b : data) checksum ^= b;
            data.push_back(checksum);
            break;
        }
        case DataType::SIMPLE_SIGNAL: {
            std::string text = custom_input.empty() ?
                "Hello from radio channel!" : custom_input;
            data.insert(data.end(), text.begin(), text.end());
            break;
        }
        case DataType::IMAGE: {
            int width = 100, height = 100;
            data.push_back(0x89); data.push_back(0x50);
            data.push_back(0x4E); data.push_back(0x47);
            for (int y = 0; y < height; y++) {
                data.push_back(0x00);
                for (int x = 0; x < width; x++) {
                    int pixel = (x + y * 2) % 256;
                    data.push_back(static_cast<uint8_t>(pixel));
                }
            }
            break;
        }
        case DataType::AUDIO: {
            int num_samples = 8000;
            data.push_back(0x52); data.push_back(0x49);
            data.push_back(0x46); data.push_back(0x46);
            for (int i = 0; i < num_samples; i++) {
                double sample = sin(2.0 * 3.14159 * 440.0 * i / 8000);
                data.push_back(static_cast<uint8_t>(sample * 127.0 + 128.0));
            }
            break;
        }
        case DataType::FILE_DATA: {
            std::string content =
                "This is a demo file for testing the radio channel encryption and decryption module.\n";
            for (int i = 0; i < 50; i++) {
                content += "Line " + std::to_string(i) +
                    ": This is test data for demonstrating the module operation.\n";
            }
            data.insert(data.end(), content.begin(), content.end());
            break;
        }
    }

    return data;
}

// ============================================================
// Run full emulation
// ============================================================
static void runEmulation(ConsoleUI& ui, DataType type,
                         const ChannelConfig& config,
                         const std::string& custom_input,
                         const std::string& user_output_path = "") {
    // Create output directory
    std::filesystem::create_directories("output");

    std::string original_path = "output/original_input.tmp";
    std::string encrypted_path = "output/encrypted.tmp";
    std::string decrypted_path = "output/decrypted.tmp";
    std::string output_path;
    std::string original_file_path;  // Оригинальный путь к файлу для сохранения

    // Generate or read data
    if (type == DataType::FILE_DATA || type == DataType::IMAGE ||
        type == DataType::AUDIO) {
        std::string file_path = ui.getInput("Введите путь к файлу: ");

        if (!file_path.empty()) {
            try {
                auto file_data = readFileToBytes(file_path);
                if (!file_data.empty()) {
                    saveBytesToFile(file_data, original_path);
                    // Извлекаем расширение из оригинального файла
                    std::string ext = file_path.substr(file_path.find_last_of("."));
                    output_path = "obtaining/receiver" + ext;
                    original_file_path = file_path;
                    cout_u("Файл прочитан: " + std::to_string(file_data.size()) + " байт\n");
                }
            } catch (const std::exception& e) {
                cout_u("Не удалось прочитать файл: " + std::string(e.what()) + "\n");
                cout_u("Создаются тестовые данные...\n");
            }
        }

        if (!std::filesystem::exists(original_path)) {
            cout_u("Создаются тестовые данные...\n");
            auto sample_data = createSampleData(type, custom_input);
            saveBytesToFile(sample_data, original_path);
            saveBytesToFile(sample_data, "output/original.bin");
            output_path = std::string("obtaining/receiver_output") +
                (type == DataType::IMAGE ? ".png" : type == DataType::AUDIO ? ".wav" : ".dat");
            if (!original_file_path.empty()) {
                std::string ext = original_file_path.substr(original_file_path.find_last_of("."));
                output_path = "obtaining/receiver" + ext;
            }
        }
    } else {
        auto sample_data = createSampleData(type, custom_input);
        saveBytesToFile(sample_data, original_path);
        saveBytesToFile(sample_data, "output/original.bin");
        output_path = user_output_path.empty() ? "obtaining/receiver_output.txt" : user_output_path;
    }

    std::vector<uint8_t> data = readFileToBytes(original_path);
    size_t original_size = data.size();

    cout_u("\n=== ЗАПУСК ЭМУЛЯЦИИ ===\n\n");
    cout_u("Тип данных: " + std::to_string(static_cast<int>(type)) + "\n");
    cout_u("Размер: " + std::to_string(original_size) + " байт\n");
    cout_u("Настройки канала:\n");
    cout_u("  Помехи: " + RadioChannel::noiseDescription(
        config.noise_type, config.noise_strength) + "\n");
    cout_u("  Задержка: " + std::to_string(config.latency_ms) + " мс\n");
    cout_u("  Потеря пакетов: "
              + std::to_string(static_cast<int>(config.packet_loss_rate * 100)) + "%\n\n");

    // === ЗАПУСК ЭМУЛЯЦИИ В ТЕКУЩЕМ ТЕРМИНАЛЕ ===
    cout_u("Запуск эмуляции...\n");

    // Создаём TerminalEmulator с лог-файлами
    std::string server_log = "output/server.log";
    std::string receiver_log = "output/receiver.log";
    TerminalEmulator term("СЕРВЕР", "ПРИЁМНИК", server_log, receiver_log);
    
    // Запускаем сервер в отдельном потоке
    std::thread server_thread([&term, &data, &type, &config, &encrypted_path]() {
        runServer(term, data, type, config, encrypted_path, true);
    });

    // Ждём завершения сервера (шифрование + сохранение)
    server_thread.join();

    // Запускаем приёмник — только после сервера
    std::thread receiver_thread([&term, &config, &encrypted_path, &decrypted_path, &type, &output_path]() {
        runReceiver(term, config, encrypted_path, output_path, type, "output/keys.tmp");
    });

    receiver_thread.join();

    cout_u("\n--- ЗАВЕРШЕНИЕ ---\n");
    cout_u("Эмуляция завершена.\n");

    // Читаем из правильного файла (output_path)
    std::vector<uint8_t> received;
    try {
        received = readFileToBytes(output_path);
    } catch (...) {
        try {
            received = readFileToBytes(decrypted_path);
        } catch (...) {
            received = {};
        }
    }
    ui.showResults(RadioChannel::ChannelStats{}, original_size,
                   received.size(), type);
}

// ============================================================
// Main
// ============================================================
int main() {
    // Устанавливаем UTF-8 до любого вывода
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, "en_US.UTF-8");
    std::ios_base::sync_with_stdio(true);

    ConsoleUI ui;
    bool running = true;

    // Create output directory
    std::filesystem::create_directories("output");

    while (running) {
        int choice = ui.showMainMenu();

        switch (choice) {
            case 1: { // Отправить сигнал
                DataType data_type = DataType::SIMPLE_SIGNAL;
                std::string custom_input = ui.getInput("Введите текст сигнала: ");
                if (custom_input.empty()) custom_input = "Test signal from radio module";
                ChannelConfig config;
                config.packet_size_bytes = 61;
                config.bandwidth_bps = 9600.0f;
                config.noise_type = NoiseType::NONE;
                config.latency_ms = 10;
                config.jitter_ms = 2;
                config.packet_loss_rate = 0.0f;
                // Добавляем временную метку в имя файла
                auto now = std::chrono::system_clock::now();
                auto time_t = std::chrono::system_clock::to_time_t(now);
                struct tm tm_buf;
                localtime_s(&tm_buf, &time_t);
                char time_str[20];
                strftime(time_str, sizeof(time_str), "%Y%m%d_%H%M%S", &tm_buf);
                std::string output_path = "obtaining/signal_" + std::string(time_str) + ".txt";
                // Передаём output_path в runEmulation
                runEmulation(ui, data_type, config, custom_input, output_path);
                break;
            }

            case 0: { // Exit
                running = false;
                cout_u("\nПрограмма завершена.\n");
                break;
            }

            default:
                cout_u("Неверный выбор. Попробуйте снова.\n");
                break;
        }
    }

    return 0;
}
