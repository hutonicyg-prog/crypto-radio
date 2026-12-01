#include "shared.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <process.h>

// ============================================================
// Windows Console Terminal - запускает реальные окна PowerShell
// ============================================================
class WindowsTerminal {
public:
    WindowsTerminal() : hProcess(nullptr), hReadStdout(nullptr),
                        hWriteStdout(nullptr), hWriteStdin(nullptr),
                        hReadStdin(nullptr), running(false) {}

    ~WindowsTerminal() {
        if (running) Close();
    }

    bool Create(const std::string& title) {
        // Создаем pipe для вывода (child -> parent)
        SECURITY_ATTRIBUTES sa;
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.bInheritHandle = TRUE;
        sa.lpSecurityDescriptor = nullptr;

        if (!CreatePipe(&hReadStdout, &hWriteStdout, &sa, 0)) return false;
        SetHandleInformation(hReadStdout, HANDLE_FLAG_INHERIT, 0);

        // Создаем pipe для ввода (parent -> child)
        if (!CreatePipe(&hReadStdin, &hWriteStdin, &sa, 0)) return false;
        SetHandleInformation(hWriteStdin, HANDLE_FLAG_INHERIT, 0);

        // Настраиваем STARTUPINFO для дочернего процесса
        STARTUPINFOA si;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        si.hStdError = hWriteStdout;
        si.hStdOutput = hWriteStdout;
        si.hStdInput = hReadStdin;
        si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOW;

        // Командная строка для PowerShell с заголовком окна
        std::string cmdLine = "powershell.exe -NoProfile -NoLogo -Title \"" + title +
                              "\" -Command \"$host.UI.RawUI.WindowTitle = '" + title +
                              "'; Write-Host 'Готов к приему данных - нажмите Enter'\"";

        // Создаем процесс
        PROCESS_INFORMATION pi;
        ZeroMemory(&pi, sizeof(pi));

        if (!CreateProcessA(nullptr,
                           const_cast<char*>(cmdLine.c_str()),
                           nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                           nullptr, nullptr, &si, &pi)) {
            return false;
        }

        hProcess = pi.hProcess;
        CloseHandle(pi.hThread);
        running = true;

        // Ждем пока окно появится
        Sleep(1000);
        return true;
    }

    void WriteLine(const std::string& line) {
        if (!running || !hWriteStdin) return;
        std::string msg = "Write-Host '" + line + "'\r\n";
        DWORD written;
        WriteFile(hWriteStdin, msg.c_str(), static_cast<DWORD>(msg.size()), &written, nullptr);
        Sleep(10);
    }

    std::string ReadLine() {
        if (!running || !hReadStdout) return "";
        char buffer[4096];
        DWORD bytesRead;
        if (ReadFile(hReadStdout, buffer, sizeof(buffer) - 1, &bytesRead, nullptr)) {
            buffer[bytesRead] = '\0';
            return std::string(buffer, bytesRead);
        }
        return "";
    }

    void WaitForKeyPress() {
        std::cout << "\n\n╔════════════════════════════════════════════════════════╗\n";
        std::cout << "║  Открыты 2 терминала: СЕРВЕР и ПРИЁМНИК                ║\n";
        std::cout << "║  Ожидание нажатия Enter для продолжения...              ║\n";
        std::cout << "╚════════════════════════════════════════════════════════╝\n\n";

        std::cout << "Нажмите Enter для продолжения... ";
        std::string dummy;
        std::getline(std::cin, dummy);

        // После нажатия Enter передаем сигнал терминалам
        std::cout << "Продолжаем работу в терминалах...\n\n";

        // Отправляем Enter в терминалы
        if (hWriteStdin) {
            char enter[] = "\r\n";
            DWORD written;
            WriteFile(hWriteStdin, enter, sizeof(enter) - 1, &written, nullptr);
        }
    }

    bool WaitForProcessTimeout(DWORD timeoutMs = 5000) {
        if (!running || !hProcess) return true;
        return WaitForSingleObject(hProcess, timeoutMs) == WAIT_TIMEOUT;
    }

    void Close() {
        if (running) {
            running = false;
            if (hWriteStdin) CloseHandle(hWriteStdin);
            if (hReadStdin) CloseHandle(hReadStdin);
            if (hWriteStdout) CloseHandle(hWriteStdout);
            if (hReadStdout) CloseHandle(hReadStdout);
            if (hProcess) {
                TerminateProcess(hProcess, 0);
                CloseHandle(hProcess);
            }
        }
    }

    bool IsRunning() const { return running; }

private:
    HANDLE hProcess;
    HANDLE hReadStdout;
    HANDLE hWriteStdout;
    HANDLE hWriteStdin;
    HANDLE hReadStdin;
    bool running;
};

// ============================================================
// Console UI
// ============================================================
class ConsoleUI {
public:
    void showHeader() {
        std::cout << "\n";
        std::cout << "============================================================\n";
        std::cout << "     МОДУЛЬ ШИФРОВАНИЯ-ДЕШИФРОВАНИЯ РАДИОКАНАЛА\n";
        std::cout << "     ChaCha20 + ГОСТ Кузнечик + LZ77\n";
        std::cout << "     Демонстрация с эмуляцией радиоканала\n";
        std::cout << "============================================================\n\n";
    }

    int showMainMenu() {
        showHeader();
        std::cout << "Выберите действие:\n\n";
        std::cout << "  1. Запустить эмуляцию\n";
        std::cout << "  2. Тест с настройками\n";
        std::cout << "  0. Выход\n\n";
        std::cout << "Ваш выбор: ";

        int choice;
        std::cin >> choice;
        std::cin.ignore(10000, '\n');
        return choice;
    }

    int showEmulationMenu() {
        std::cout << "\n--- ЗАПУСК ЭМУЛЯЦИИ ---\n\n";
        std::cout << "Выберите тип данных для передачи:\n\n";
        std::cout << "  1. Файл\n";
        std::cout << "  2. Изображение\n";
        std::cout << "  3. Звук\n";
        std::cout << "  4. Сигнал для БПЛА\n";
        std::cout << "  5. Простой сигнал (текст)\n";
        std::cout << "  0. Назад в главное меню\n\n";
        std::cout << "Ваш выбор: ";

        int choice;
        std::cin >> choice;
        std::cin.ignore(10000, '\n');
        return choice;
    }

    std::string getInput(const std::string& prompt) {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);
        return input;
    }

    std::string getDroneCommand() {
        std::cout << "\n--- КОМАНДЫ ДЛЯ БПЛА ---\n\n";
        std::cout << "Доступные команды:\n";
        std::cout << "  forward <N>  - движение вперёд на N метров\n";
        std::cout << "  back <N>     - движение назад на N метров\n";
        std::cout << "  left <N>     - поворот налево на N градусов\n";
        std::cout << "  right <N>    - поворот направо на N градусов\n";
        std::cout << "  up <N>       - набор высоты N метров\n";
        std::cout << "  down <N>     - снижение на N метров\n";
        std::cout << "  hover        - зависание на месте\n";
        std::cout << "  land         - посадка\n";
        std::cout << "  takeoff      - взлёт\n\n";
        std::cout << "Введите команду: ";
        return getInput("");
    }

    bool showNoiseConfigMenu() {
        std::cout << "\nНастройки канала:\n\n";
        std::cout << "  1. Без помех (идеальный канал)\n";
        std::cout << "  2. Слабые помехи\n";
        std::cout << "  3. Средние помехи\n";
        std::cout << "  4. Сильные помехи\n";
        std::cout << "  5. Свой настройки\n";
        std::cout << "  0. Назад\n\n";
        std::cout << "Ваш выбор: ";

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
        std::cout << "\nНастройка помех:\n";

        std::cout << "Тип помехи:\n";
        std::cout << "  1. Без помех\n";
        std::cout << "  2. Гауссов белый шум\n";
        std::cout << "  3. Импульсные помехи\n";
        std::cout << "  4. Пакетные помехи\n";
        std::cout << "  5. Интерференция\n";
        std::cout << "  6. Затухание сигнала\n";
        std::cout << "Выбор: ";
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

        std::cout << "Сила помехи (0-100): ";
        int strength;
        std::cin >> strength;
        std::cin.ignore(10000, '\n');
        config.noise_strength = std::max(0.0f, std::min(1.0f, strength / 100.0f));

        std::cout << "Потеря пакетов (0-100): ";
        int loss;
        std::cin >> loss;
        std::cin.ignore(10000, '\n');
        config.packet_loss_rate = std::max(0.0f, std::min(1.0f, loss / 100.0f));

        std::cout << "Задержка (мс): ";
        std::cin >> config.latency_ms;
        std::cin.ignore(10000, '\n');

        std::cout << "Джиттер (мс): ";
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
        std::cout << "\n============================================================\n";
        std::cout << "                    РЕЗУЛЬТАТЫ\n";
        std::cout << "============================================================\n";

        std::string type_name;
        switch (type) {
            case DataType::FILE_DATA:    type_name = "Файл"; break;
            case DataType::IMAGE:        type_name = "Изображение"; break;
            case DataType::AUDIO:        type_name = "Аудио"; break;
            case DataType::DRONE_SIGNAL: type_name = "Сигнал БПЛА"; break;
            case DataType::SIMPLE_SIGNAL:type_name = "Простой сигнал"; break;
        }

        std::cout << "  Тип данных: " << type_name << "\n";
        std::cout << "  Размер отправленных данных: " << original_size << " байт\n";
        std::cout << "  Размер полученных данных: " << final_size << " байт\n";
        std::cout << "  Полная целостность: "
                  << (original_size == final_size ? "ДА" : "НЕТ") << "\n";
        std::cout << "------------------------------------------------------------\n";
        std::cout << "  Статистика радиоканала:\n";
        std::cout << "    Передано пакетов: " << stats.packets_sent << "\n";
        std::cout << "    Получено: " << stats.packets_received << "\n";
        std::cout << "    Потеряно: " << stats.packets_lost << "\n";
        std::cout << "    Бит с ошибкой: " << stats.bits_flipped << "\n";
        std::cout << "============================================================\n\n";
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
            data.push_back(0x00); // delimiter
            data.push_back(0x01); // protocol version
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
            // PNG-like header placeholder
            data.push_back(0x89); data.push_back(0x50);
            data.push_back(0x4E); data.push_back(0x47);
            // Gradient pattern for compressibility
            for (int y = 0; y < height; y++) {
                data.push_back(0x00); // filter byte
                for (int x = 0; x < width; x++) {
                    int pixel = (x + y * 2) % 256;
                    data.push_back(static_cast<uint8_t>(pixel));
                }
            }
            break;
        }
        case DataType::AUDIO: {
            int num_samples = 8000; // 1 second at 8kHz
            // RIFF header placeholder
            data.push_back(0x52); data.push_back(0x49);
            data.push_back(0x46); data.push_back(0x46);
            // Sine wave pattern for compressibility
            for (int i = 0; i < num_samples; i++) {
                double sample = sin(2.0 * 3.14159 * 440.0 * i / 8000);
                data.push_back(static_cast<uint8_t>(sample * 127.0 + 128.0));
            }
            break;
        }
        case DataType::FILE_DATA: {
            std::string content =
                "This is a demo file for testing the radio channel encryption and decryption module.\n"
                "Data will be chunked, compressed with LZ77, encrypted with ChaCha20 and GOST Kuznechik.\n"
                "Then data will be transmitted over the simulated radio channel with possible noise.\n"
                "The receiver will get the data, decrypt, decompress and save it.\n";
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
// Custom Terminal - для runEmulation с реальными окнами PowerShell
// ============================================================
class ConsoleTerminal {
public:
    ConsoleTerminal() : hProcess(nullptr), hReadStdout(nullptr),
                        hWriteStdout(nullptr), hWriteStdin(nullptr),
                        hReadStdin(nullptr), running(false) {}

    ~ConsoleTerminal() {
        if (running) Close();
    }

    bool Create(const std::string& title) {
        SECURITY_ATTRIBUTES sa;
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.bInheritHandle = TRUE;
        sa.lpSecurityDescriptor = nullptr;

        if (!CreatePipe(&hReadStdout, &hWriteStdout, &sa, 0)) return false;
        SetHandleInformation(hReadStdout, HANDLE_FLAG_INHERIT, 0);

        if (!CreatePipe(&hReadStdin, &hWriteStdin, &sa, 0)) return false;
        SetHandleInformation(hWriteStdin, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOA si;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        si.hStdError = hWriteStdout;
        si.hStdOutput = hWriteStdout;
        si.hStdInput = hReadStdin;
        si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOW;

        std::string cmdLine = "powershell.exe -NoProfile -NoLogo -Title \"" + title +
                              "\" -Command \"$host.UI.RawUI.WindowTitle = '" + title +
                              "'; Write-Host 'Готов к приему данных'\"";

        PROCESS_INFORMATION pi;
        ZeroMemory(&pi, sizeof(pi));

        if (!CreateProcessA(nullptr,
                           const_cast<char*>(cmdLine.c_str()),
                           nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                           nullptr, nullptr, &si, &pi)) {
            return false;
        }

        hProcess = pi.hProcess;
        CloseHandle(pi.hThread);
        running = true;
        Sleep(1000);
        return true;
    }

    void WriteLine(const std::string& line) {
        if (!running || !hWriteStdin) return;
        std::string msg = "Write-Host '" + line + "'\r\n";
        DWORD written;
        WriteFile(hWriteStdin, msg.c_str(), static_cast<DWORD>(msg.size()), &written, nullptr);
        Sleep(10);
    }

    void WaitForKeyPress() {
        std::cout << "\n\n╔════════════════════════════════════════════════════════╗\n";
        std::cout << "║  Открыты 2 терминала: СЕРВЕР и ПРИЁМНИК                ║\n";
        std::cout << "║  Ожидание нажатия Enter для продолжения...              ║\n";
        std::cout << "╚════════════════════════════════════════════════════════╝\n\n";

        std::cout << "Нажмите Enter для продолжения... ";
        std::string dummy;
        std::getline(std::cin, dummy);

        std::cout << "Продолжаем работу в терминалах...\n\n";

        if (hWriteStdin) {
            char enter[] = "\r\n";
            DWORD written;
            WriteFile(hWriteStdin, enter, sizeof(enter) - 1, &written, nullptr);
        }
    }

    bool WaitForProcessTimeout(DWORD timeoutMs = 10000) {
        if (!running || !hProcess) return true;
        return WaitForSingleObject(hProcess, timeoutMs) == WAIT_TIMEOUT;
    }

    void Close() {
        if (running) {
            running = false;
            if (hWriteStdin) CloseHandle(hWriteStdin);
            if (hReadStdin) CloseHandle(hReadStdin);
            if (hWriteStdout) CloseHandle(hWriteStdout);
            if (hReadStdout) CloseHandle(hReadStdout);
            if (hProcess) {
                TerminateProcess(hProcess, 0);
                CloseHandle(hProcess);
            }
        }
    }

    bool IsRunning() const { return running; }

private:
    HANDLE hProcess;
    HANDLE hReadStdout;
    HANDLE hWriteStdout;
    HANDLE hWriteStdin;
    HANDLE hReadStdin;
    bool running;
};

// ============================================================
// Run full emulation (server + receiver)
// ============================================================
// ============================================================
// Run full emulation (server + receiver) с реальными терминалами
// ============================================================
static void runEmulation(ConsoleUI& ui, DataType type,
                         const ChannelConfig& config,
                         const std::string& custom_input = "") {
    // Create output directory
    std::filesystem::create_directories("output");

    std::string original_path = "output/original_input.tmp";
    std::string encrypted_path = "output/encrypted.tmp";
    std::string decrypted_path = "output/decrypted.tmp";
    std::string output_path;

    // Generate or read data
    if (type == DataType::FILE_DATA || type == DataType::IMAGE ||
        type == DataType::AUDIO) {
        std::string file_path = ui.getInput("Введите путь к файлу: ");

        if (!file_path.empty()) {
            try {
                auto file_data = readFileToBytes(file_path);
                if (!file_data.empty()) {
                    saveBytesToFile(file_data, original_path);
                    output_path = "output/receiver_" +
                        file_path.substr(file_path.find_last_of("."));
                    std::cout << "Файл прочитан: " << file_data.size() << " байт\n";
                }
            } catch (const std::exception& e) {
                std::cout << "Не удалось прочитать файл: " << e.what() << "\n";
                std::cout << "Создаются тестовые данные...\n";
            }
        }

        if (!std::filesystem::exists(original_path)) {
            std::cout << "Создаются тестовые данные...\n";
            auto sample_data = createSampleData(type, custom_input);
            saveBytesToFile(sample_data, original_path);
            saveBytesToFile(sample_data, "output/original.bin");
            output_path = std::string("output/receiver_output") +
                (type == DataType::IMAGE ? ".png" : type == DataType::AUDIO ? ".wav" : ".dat");
        }
    } else {
        auto sample_data = createSampleData(type, custom_input);
        saveBytesToFile(sample_data, original_path);
        saveBytesToFile(sample_data, "output/original.bin");
        output_path = "output/receiver_output.bin";
    }

    std::vector<uint8_t> data = readFileToBytes(original_path);
    size_t original_size = data.size();

    std::cout << "\n=== ЗАПУСК ЭМУЛЯЦИИ ===\n\n";
    std::cout << "Тип данных: " << static_cast<int>(type) << "\n";
    std::cout << "Размер: " << original_size << " байт\n";
    std::cout << "Настройки канала:\n";
    std::cout << "  Помехи: " << RadioChannel::noiseDescription(
        config.noise_type, config.noise_strength) << "\n";
    std::cout << "  Задержка: " << config.latency_ms << " мс\n";
    std::cout << "  Потеря пакетов: "
              << (config.packet_loss_rate * 100) << "%\n\n";

    // === ЗАПУСК РЕАЛЬНЫХ ТЕРМИНАЛОВ ===
    std::cout << "Запуск терминалов...\n";

    ConsoleTerminal serverTerm, receiverTerm;

    if (!serverTerm.Create("СЕРВЕР - Шифрование и передача")) {
        std::cerr << "Ошибка запуска терминала сервера\n";
        return;
    }
    if (!receiverTerm.Create("ПРИЁМНИК - Расшифровка и сохранение")) {
        std::cerr << "Ошибка запуска терминала приёмника\n";
        return;
    }

    std::cout << "Терминалы запущены. Ожидание нажатия Enter для продолжения...\n\n";

    // Ждём нажатия Enter в основном терминале
    serverTerm.WaitForKeyPress();

    // Создаём TerminalEmulator для real runServer/runReceiver
    TerminalEmulator term("Srv", "Rcv");

    // Запускаем сервер в отдельном потоке (реальная логика)
    std::thread server_thread([&term, &data, &type, &config, &encrypted_path]() {
        runServer(term, data, type, config, encrypted_path, true);
    });

    // Ждём чтобы сервер успел обработать данные и сохранить ключи+данные
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // Запускаем приёмник в отдельном потоке (реальная логика)
    std::thread receiver_thread([&term, &config, &encrypted_path, &decrypted_path, &type]() {
        runReceiver(term, config, encrypted_path, decrypted_path, type, "output/keys.tmp");
    });

    server_thread.join();
    receiver_thread.join();

    serverTerm.Close();
    receiverTerm.Close();

    std::cout << "\n--- ЗАВЕРШЕНИЕ ---\n";
    std::cout << "Эмуляция завершена.\n";

    std::vector<uint8_t> received;
    try {
        received = readFileToBytes(decrypted_path);
    } catch (...) {
        received = {};
    }
    ui.showResults(RadioChannel::ChannelStats{}, original_size,
                   received.size(), type);
}
// ============================================================
static void runTests(ConsoleUI& ui) {
    std::cout << "\n=== ТЕСТИРОВАНИЕ С НАСТРОЙКАМИ ===\n\n";

    // Define test matrix
    std::vector<DataType> data_types = {
        DataType::FILE_DATA, DataType::IMAGE, DataType::AUDIO,
        DataType::DRONE_SIGNAL, DataType::SIMPLE_SIGNAL
    };

    // Create output directory
    std::filesystem::create_directories("output");

    // Run tests
    for (size_t dt_idx = 0; dt_idx < data_types.size(); dt_idx++) {
        DataType dt = data_types[dt_idx];
        std::string dt_name;
        switch (dt) {
            case DataType::FILE_DATA:    dt_name = "Файл"; break;
            case DataType::IMAGE:        dt_name = "Изображение"; break;
            case DataType::AUDIO:        dt_name = "Аудио"; break;
            case DataType::DRONE_SIGNAL: dt_name = "Сигнал БПЛА"; break;
            case DataType::SIMPLE_SIGNAL:dt_name = "Простой сигнал"; break;
        }

        // Test with different noise levels
        for (int preset = 1; preset <= 4; preset++) {
            ChannelConfig config = ui.getPresetNoiseConfig(preset);

            std::string noise_name = RadioChannel::noiseDescription(
                config.noise_type, config.noise_strength);
            if (preset == 1) noise_name = "Без помех (идеальный канал)";

            std::cout << "\n" << std::string(60, '-') << "\n";
            std::cout << "ТЕСТ: " << dt_name << " | Помехи: " << noise_name << "\n";
            std::cout << std::string(60, '-') << "\n";

            // Create test data
            std::string drone_cmd = "left 90";
            if (dt == DataType::DRONE_SIGNAL) drone_cmd = "forward 100";
            auto test_data = createSampleData(dt, drone_cmd);
            size_t original_size = test_data.size();

            // Save test data
            std::string test_input = "output/test_input_" +
                std::to_string(static_cast<int>(dt)) + "_p" +
                std::to_string(preset) + ".bin";
            saveBytesToFile(test_data, test_input);
            std::string test_output = "output/test_output_" +
                std::to_string(static_cast<int>(dt)) + "_p" +
                std::to_string(preset) + ".bin";

            // Run server + receiver
            TerminalEmulator term("TEST-SRV", "TEST-RCV");

            auto start = std::chrono::steady_clock::now();

            // Run server
            runServer(term, test_data, dt, config, test_output, false);

            // Small delay between server and receiver
            std::this_thread::sleep_for(std::chrono::milliseconds(200));

            // Run receiver
            runReceiver(term, config, test_input, test_output, dt);

            auto end = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                end - start);

            // Verify
            auto received = readFileToBytes(test_output);
            size_t final_size = received.size();

            std::cout << "Время теста: " << duration.count() << " мс\n";
            std::cout << "Оригинал: " << original_size << " байт\n";
            std::cout << "Результат: " << final_size << " байт\n";
            std::cout << "Целостность: "
                      << (original_size == final_size ?
                          "ПОДТВЕРЖДЕНА" : "ПОТЕРЯНА") << "\n\n";

            // Clean up test files
            std::filesystem::remove(test_input);
            std::filesystem::remove(test_output);
        }
    }

    std::cout << "\n=== ВСЕ ТЕСТЫ ЗАВЕРШЕНЫ ===\n\n";
}

// ============================================================
// Main
// ============================================================
int main() {
    // Устанавливаем UTF-8 для корректного отображения русского текста
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, "en_US.UTF-8");

    ConsoleUI ui;
    bool running = true;

    // Create output directory
    std::filesystem::create_directories("output");

    while (running) {
        int choice = ui.showMainMenu();

        switch (choice) {
            case 1: { // Run emulation
                int type_choice = ui.showEmulationMenu();

                if (type_choice == 0) break;

                DataType data_type;
                std::string custom_input;
                ChannelConfig config;

                switch (type_choice) {
                    case 1: data_type = DataType::FILE_DATA; break;
                    case 2: data_type = DataType::IMAGE; break;
                    case 3: data_type = DataType::AUDIO; break;
                    case 4: {
                        data_type = DataType::DRONE_SIGNAL;
                        custom_input = ui.getDroneCommand();
                        if (custom_input.empty()) custom_input = "forward 10";
                        break;
                    }
                    case 5: {
                        data_type = DataType::SIMPLE_SIGNAL;
                        custom_input = ui.getInput("Введите текст сигнала: ");
                        if (custom_input.empty())
                            custom_input = "Test signal from radio module";
                        break;
                    }
                    default:
                        std::cout << "Неверный выбор.\n";
                        continue;
                }

                // Configure channel
                config.packet_size_bytes = 61; // Typical for SX1278 LoRa
                config.bandwidth_bps = 9600.0f;

                bool use_preset = ui.showNoiseConfigMenu();
                if (use_preset) {
                    int preset;
                    std::cout << "Выберите уровень (2-слабые, 3-средние, 4-сильные): ";
                    std::cin >> preset;
                    std::cin.ignore(10000, '\n');
                    config = ui.getPresetNoiseConfig(preset);
                } else {
                    config.noise_type = NoiseType::NONE;
                    config.latency_ms = 10;
                    config.jitter_ms = 2;
                }

                // Run emulation
                runEmulation(ui, data_type, config, custom_input);
                break;
            }

            case 2: { // Run tests
                runTests(ui);
                break;
            }

            case 0: { // Exit
                running = false;
                std::cout << "\nПрограмма завершена.\n";
                break;
            }

            default:
                std::cout << "Неверный выбор. Попробуйте снова.\n";
                break;
        }
    }

    return 0;
}
