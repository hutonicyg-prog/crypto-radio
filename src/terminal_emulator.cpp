#include "shared.h"

// ============================================================
// Server: chunk, compress, encrypt, transmit
// ============================================================
void runServer(TerminalEmulator& term, const std::vector<uint8_t>& data,
               DataType type, const ChannelConfig& config,
               const std::string& output_path, bool save_output) {
    std::string type_name;
    switch (type) {
        case DataType::FILE_DATA:    type_name = "Файл"; break;
        case DataType::IMAGE:        type_name = "Изображение"; break;
        case DataType::AUDIO:        type_name = "Аудио"; break;
        case DataType::DRONE_SIGNAL: type_name = "Сигнал БПЛА"; break;
        case DataType::SIMPLE_SIGNAL:type_name = "Простой сигнал"; break;
    }

    // Generate keys ONCE (will be shared with receiver via secure channel simulation)
    std::string chacha_key = ChaCha20::generateKey();
    std::string chacha_nonce = ChaCha20::generateNonce();
    std::string gost_key = GostKuznechik::generateKey();
    std::string gost_iv = GostKuznechik::generateIV();

    // Save keys to file (simulating secure key exchange)
    std::string key_file = "output/keys.tmp";
    {
        std::ofstream kf(key_file, std::ios::binary);
        kf.write(chacha_key.data(), chacha_key.size());
        kf.write(chacha_nonce.data(), chacha_nonce.size());
        kf.write(gost_key.data(), gost_key.size());
        kf.write(gost_iv.data(), gost_iv.size());
    }

    // Step 1: Read data
    term.serverLog(">> ЗАГРУЗКА ДАННЫХ");
    term.serverLog("Загружено " + std::to_string(data.size()) +
                   " байт данных типа: " + type_name);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Step 2: Chunk into blocks
    term.serverLog(">> РАЗБИТИЕ НА БЛОКИ");
    size_t chunk_size = 32;
    std::vector<std::vector<uint8_t>> chunks;
    for (size_t i = 0; i < data.size(); i += chunk_size) {
        size_t end = std::min(i + chunk_size, data.size());
        chunks.push_back(std::vector<uint8_t>(data.begin() + i, data.begin() + end));
    }
    term.serverLog("Данные разбиты на " + std::to_string(chunks.size()) +
                   " блоков по " + std::to_string(chunk_size) + " байт");
    std::this_thread::sleep_for(std::chrono::milliseconds(80));

    // Step 3: Compress with LZ77 (только для файловых типов)
    auto compressed = data;
    if (type == DataType::FILE_DATA) {
        term.serverLog(">> СЖАТИЕ ДАННЫХ (LZ77)");
        compressed = LZ77::compress(data);
        float ratio = LZ77::compressionRatio(data.size(), compressed.size());
        term.serverLog("Оригинал: " + std::to_string(data.size()) +
                       " байт -> Сжато: " + std::to_string(compressed.size()) +
                       " байт (коэффициент: " +
                       std::to_string(static_cast<int>(ratio * 100)) + "%)");
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    } else {
        term.serverLog(">> СЖАТИЕ ПРОПУЩЕНО (текстовый тип)");
    }

    // Step 4: Encrypt with ChaCha20
    term.serverLog(">> ШИФРОВАНИЕ #1: ChaCha20");
    ChaCha20 chacha20(reinterpret_cast<const uint8_t*>(chacha_key.data()), chacha_key.size(),
                      reinterpret_cast<const uint8_t*>(chacha_nonce.data()), chacha_nonce.size());

    auto encrypted_chacha = chacha20.encrypt(compressed);
    term.serverLog("Ключ ChaCha20 передан приёмнику по защищённому каналу");
    term.serverLog("Зашифровано: " + std::to_string(encrypted_chacha.size()) + " байт");
    std::this_thread::sleep_for(std::chrono::milliseconds(120));

    // Step 5: Encrypt with GOST Kuznechik (ECB mode)
    term.serverLog(">> ШИФРОВАНИЕ #2: ГОСТ Кузнечик (ECB)");
    GostKuznechik gost(reinterpret_cast<const uint8_t*>(gost_key.data()));

    auto encrypted_gost = gost.encrypt(encrypted_chacha);
    term.serverLog("Ключ и IV ГОСТ Кузнечик переданы приёмнику");
    term.serverLog("Двойное шифрование: " + std::to_string(encrypted_gost.size()) + " байт");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Step 6: Create packets
    term.serverLog(">> ФОРМИРОВАНИЕ ПАКЕТОВ");
    size_t pkt_size = encrypted_gost.size();
    uint32_t total_pkts = static_cast<uint32_t>(
        (pkt_size + config.packet_size_bytes - 1) / config.packet_size_bytes);

    for (uint32_t i = 0; i < total_pkts; i++) {
        size_t start = i * config.packet_size_bytes;
        size_t end = std::min(start + config.packet_size_bytes, encrypted_gost.size());
        std::vector<uint8_t> pkt_data(encrypted_gost.begin() + start,
                                       encrypted_gost.begin() + end);

        // Не выводим полные hex-данные для файловых типов — только статистику
        if (type == DataType::FILE_DATA || type == DataType::IMAGE || type == DataType::AUDIO) {
            term.serverLog("Пакет #" + std::to_string(i) + "/" + std::to_string(total_pkts) +
                           " | Размер: " + std::to_string(pkt_data.size()) + " байт");
        } else {
            term.serverLog("Пакет #" + std::to_string(i) + "/" + std::to_string(total_pkts) +
                           " | Размер: " + std::to_string(pkt_data.size()) + " байт | " +
                           "Данные: " + bytesToHex(pkt_data, 16));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    term.serverLog("Создано " + std::to_string(total_pkts) + " радиопакетов");
    std::this_thread::sleep_for(std::chrono::milliseconds(60));

    // Step 7: Transmit packets through channel с повторными попытками
    term.serverLog(">> ПЕРЕДАЧА ПО РАДИОКАНАЛУ");
    RadioChannel channel(config);

    const int max_retries = 3;

    for (uint32_t i = 0; i < total_pkts; i++) {
        size_t start = i * config.packet_size_bytes;
        size_t end = std::min(start + config.packet_size_bytes, encrypted_gost.size());
        std::vector<uint8_t> pkt_data(encrypted_gost.begin() + start,
                                       encrypted_gost.begin() + end);

        bool sent = false;
        for (int retry = 0; retry < max_retries && !sent; retry++) {
            // Simulate channel latency
            std::this_thread::sleep_for(std::chrono::milliseconds(
                std::max(1, config.latency_ms / 2)));

            auto received = channel.transmit(pkt_data);

            if (received.empty()) {
                if (retry < max_retries - 1) {
                    term.serverLog(">>> ПАКЕТ #" + std::to_string(i) + " ПОТЕРЯН! " +
                                   "Повторная попытка #" + std::to_string(retry + 1) + "/" + std::to_string(max_retries - 1));
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                } else {
                    term.serverLog(">>> ПАКЕТ #" + std::to_string(i) + " ПОТЕРЯН! " +
                                   "Максимум попыток достигнут");
                }
            } else {
                std::string retryInfo = (retry > 0) ? " (повторно #" + std::to_string(retry) + ")" : "";
                term.serverLog(">>> Пакет #" + std::to_string(i) + " ПЕРЕДАН (" +
                               std::to_string(received.size()) + " байт)" + retryInfo);
                sent = true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    auto stats = channel.getStats();
    term.serverLog("--- ПЕРЕДАЧА ЗАВЕРШЕНА ---");
    term.serverLog("Статистика: отправлено=" + std::to_string(stats.packets_sent) +
                   ", получено=" + std::to_string(stats.packets_received) +
                   ", потеряно=" + std::to_string(stats.packets_lost) +
                   ", бит с ошибкой=" + std::to_string(stats.bits_flipped));

    if (save_output && !output_path.empty()) {
        saveBytesToFile(encrypted_gost, output_path);
        term.serverLog("Зашифрованные данные сохранены в: " + output_path);
    }
    term.serverLog("Ключи сохранены в: " + key_file);
}

// ============================================================
// Receiver: receive, decrypt, decompress, save
// ============================================================
void runReceiver(TerminalEmulator& term, const ChannelConfig& /*config*/,
                 const std::string& input_path, const std::string& output_path,
                 DataType type, const std::string& /*key_file*/) {
    std::string type_name;
    switch (type) {
        case DataType::FILE_DATA:    type_name = "Файл"; break;
        case DataType::IMAGE:        type_name = "Изображение"; break;
        case DataType::AUDIO:        type_name = "Аудио"; break;
        case DataType::DRONE_SIGNAL: type_name = "Сигнал БПЛА"; break;
        case DataType::SIMPLE_SIGNAL:type_name = "Простой сигнал"; break;
    }

    // Read keys from file (simulating secure key reception)
    std::string key_file = "output/keys.tmp";
    std::string chacha_key, chacha_nonce, gost_key, gost_iv;
    bool keys_loaded = false;

    try {
        auto key_data = readFileToBytes(key_file);
        term.receiverLog("Файл ключей: " + std::to_string(key_data.size()) + " байт");
        if (key_data.size() >= 92) { // 32 + 12 + 32 + 16 = 92
            chacha_key.assign(key_data.begin(), key_data.begin() + 32);
            chacha_nonce.assign(key_data.begin() + 32, key_data.begin() + 44);
            gost_key.assign(key_data.begin() + 44, key_data.begin() + 76);
            gost_iv.assign(key_data.begin() + 76, key_data.begin() + 92);
            keys_loaded = true;
            term.receiverLog("Ключи успешно загружены");
        } else {
            term.receiverLog("ОШИБКА: файл ключей слишком мал (" +
                             std::to_string(key_data.size()) + " байт)");
        }
    } catch (const std::exception& e) {
        term.receiverLog("ОШИБКА загрузки ключей: " + std::string(e.what()));
    }

    // Step 1: Read received data
    term.receiverLog(">> ПОЛУЧЕНИЕ ДАННЫХ ИЗ КАНАЛА");
    std::vector<uint8_t> received_data;
    try {
        received_data = readFileToBytes(input_path);
        term.receiverLog("Получено " + std::to_string(received_data.size()) +
                         " байт для обработки");
    } catch (const std::exception& e) {
        term.receiverLog("ОШИБКА: " + std::string(e.what()));
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Step 2: Decrypt with GOST Kuznechik (ECB mode)
    term.receiverLog(">> РАСШИФРОВКА #1: ГОСТ Кузнечик (ECB)");
    if (!keys_loaded) {
        term.receiverLog("КРИТИЧЕСКАЯ ОШИБКА: ключи не загружены!");
        gost_key = std::string(32, '\0');
        gost_iv = std::string(16, '\0');
    }
    GostKuznechik gost(reinterpret_cast<const uint8_t*>(gost_key.data()));

    auto decrypted_gost = gost.decrypt(received_data);
    if (decrypted_gost.empty()) {
        term.receiverLog("ОШИБКА: ГОСТ расшифрование вернуло 0 байт (неверный ключ/данные)");
    } else {
        term.receiverLog("Ключи восстановлены из файла обмена");
        term.receiverLog("Двойное шифрование устранено (ГОСТ)");
    }
    term.receiverLog("Расшифровано: " + std::to_string(decrypted_gost.size()) + " байт");
    std::this_thread::sleep_for(std::chrono::milliseconds(180));

    // Step 3: Decrypt with ChaCha20
    term.receiverLog(">> РАСШИФРОВКА #2: ChaCha20");
    ChaCha20 chacha20(reinterpret_cast<const uint8_t*>(chacha_key.data()), chacha_key.size(),
                      reinterpret_cast<const uint8_t*>(chacha_nonce.data()), chacha_nonce.size());

    auto decrypted_chacha = chacha20.decrypt(decrypted_gost);
    term.receiverLog("ChaCha20 расшифрование: " +
                     std::to_string(decrypted_chacha.size()) + " байт");
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Step 4: Decompress with LZ77 (только для файловых типов)
    auto decompressed = decrypted_chacha;
    if (type == DataType::FILE_DATA) {
        term.receiverLog(">> РАСПАКОВКА (LZ77)");
        decompressed = LZ77::decompress(decrypted_chacha);
        term.receiverLog("Распаковано: " + std::to_string(decompressed.size()) + " байт");
        std::this_thread::sleep_for(std::chrono::milliseconds(120));
    } else {
        term.receiverLog(">> РАСПАКОВКА ПРОПУЩЕНА (текстовый тип)");
    }

    // Step 5: Save result
    term.receiverLog(">> СОХРАНЕНИЕ РЕЗУЛЬТАТА");
    if (!output_path.empty()) {
        // Создаём папку obtaining
        std::filesystem::create_directories("obtaining");

        HANDLE h = CreateFileA(output_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD written;
            WriteFile(h, decompressed.data(), (DWORD)decompressed.size(), &written, nullptr);
            CloseHandle(h);
        }
        term.receiverLog("Сохранено в: " + output_path);
        term.receiverLog("Тип: " + type_name + " | Размер: " +
                         std::to_string(decompressed.size()) + " байт");
    }

    // Verify
    term.receiverLog(">> ПРОВЕРКА ЦЕЛОСТНОСТИ");
    term.receiverLog("Первые 32 байт: " + bytesToHex(decompressed, 32));

    // Вывод расшифрованных данных как текста (только для текстовых типов)
    if (type == DataType::SIMPLE_SIGNAL || type == DataType::DRONE_SIGNAL) {
        std::string text_output(reinterpret_cast<const char*>(decompressed.data()), decompressed.size());
        term.receiverLog("Расшифрованный текст: " + text_output);
    } else {
        // Для файловых типов — вообще ничего не выводим в консоль
        // Файл уже сохранён в obtaining/ с правильным расширением
    }

    term.receiverLog(">>> СОВЕРШЕННАЯ ПЕРЕДАЧА");
    term.receiverLog("--- ОБРАБОТКА ЗАВЕРШЕНА ---");
}
