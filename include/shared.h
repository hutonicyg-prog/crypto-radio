#pragma once
#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include <mutex>
#include <thread>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <cmath>
#include <cctype>

// Windows API для конвертации кодировки
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "chacha20.h"
#include "gost_kuznechik.h"
#include "lz77.h"
#include "radio_channel.h"

// ============================================================
// UTF-8 to OEM Console encoding converter
// ============================================================
inline std::string utf8_to_oem(const std::string& utf8) {
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (len <= 0) return utf8;
    std::wstring wide(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide[0], len);
    len = WideCharToMultiByte(CP_OEMCP, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return utf8;
    std::string oem(len, 0);
    WideCharToMultiByte(CP_OEMCP, 0, wide.c_str(), -1, &oem[0], len, nullptr, nullptr);
    return oem;
}

// ============================================================
// Data types for transmission
// ============================================================
enum class DataType {
    FILE_DATA,
    IMAGE,
    AUDIO,
    DRONE_SIGNAL,
    SIMPLE_SIGNAL
};

// ============================================================
// Terminal Emulator - simulates two separate terminals
// ============================================================
class TerminalEmulator {
public:
    TerminalEmulator(const std::string& server_name, const std::string& receiver_name)
        : server_name_(server_name), receiver_name_(receiver_name) {}

    TerminalEmulator(const std::string& server_name, const std::string& receiver_name,
                     const std::string& server_log_path, const std::string& receiver_log_path)
        : server_name_(server_name), receiver_name_(receiver_name),
          server_log_path_(server_log_path), receiver_log_path_(receiver_log_path) {
        // Создаём файлы логирования
        std::ofstream(server_log_path_);  // truncate
        std::ofstream(receiver_log_path_); // truncate
    }

    void serverLog(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "[СЕРВЕР] " << msg << "\n";
        // Запись в лог-файл
        if (!server_log_path_.empty()) {
            std::lock_guard<std::mutex> file_lock(file_mutex_);
            std::ofstream logf(server_log_path_, std::ios::app);
            if (logf.is_open()) {
                logf << "[СЕРВЕР] " << msg << "\n";
                logf.flush();
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    void receiverLog(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "[ПРИЕМНИК] " << msg << "\n";
        // Запись в лог-файл
        if (!receiver_log_path_.empty()) {
            std::lock_guard<std::mutex> file_lock(file_mutex_);
            std::ofstream logf(receiver_log_path_, std::ios::app);
            if (logf.is_open()) {
                logf << "[ПРИЕМНИК] " << msg << "\n";
                logf.flush();
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    void separator() {
        // Пусто — не выводим в основной терминал
    }

    std::string timestamp() const {
        auto now = std::chrono::steady_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count() % 1000;
        auto sec = std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()).count();
        std::ostringstream oss;
        oss << sec << "." << std::setfill('0') << std::setw(3) << ms;
        return oss.str();
    }

private:
    std::string server_name_;
    std::string receiver_name_;
    std::string server_log_path_;
    std::string receiver_log_path_;
    std::mutex mutex_;
    std::mutex file_mutex_;
};

// ============================================================
// Helper functions
// ============================================================
inline std::vector<uint8_t> readFileToBytes(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }
    return std::vector<uint8_t>(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>());
}

inline void saveBytesToFile(const std::vector<uint8_t>& data, const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
}

inline std::string bytesToHex(const std::vector<uint8_t>& data, size_t max_show = 32) {
    std::ostringstream oss;
    size_t limit = std::min(max_show, data.size());
    for (size_t i = 0; i < limit; i++) {
        oss << std::hex << std::setw(2) << std::setfill('0')
            << static_cast<int>(data[i]) << " ";
    }
    if (data.size() > max_show) {
        oss << "... (" << (data.size() - max_show) << " more)";
    }
    return oss.str();
}

inline std::string getTimestamp() {
    auto now = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count() % 1000;
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch()).count();
    std::ostringstream oss;
    oss << sec << "." << std::setfill('0') << std::setw(3) << ms;
    return oss.str();
}

// ============================================================
// Server/Receiver core functions
// ============================================================
struct RadioPacket {
    uint32_t seq_num;
    uint32_t total_packets;
    uint64_t total_size;
    uint64_t chunk_index;
    std::vector<uint8_t> data;

    RadioPacket() : seq_num(0), total_packets(0), total_size(0), chunk_index(0) {}
};

void runServer(TerminalEmulator& term, const std::vector<uint8_t>& data,
               DataType type, const ChannelConfig& config,
               const std::string& output_path, bool save_output);

void runReceiver(TerminalEmulator& term, const ChannelConfig& config,
                 const std::string& input_path, const std::string& output_path,
                 DataType type, const std::string& key_file = "");
