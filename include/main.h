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

#include "chacha20.h"
#include "gost_kuznechik.h"
#include "lz77.h"
#include "radio_channel.h"

// Data types for transmission
enum class DataType {
    FILE_DATA,
    IMAGE,
    AUDIO,
    DRONE_SIGNAL,
    SIMPLE_SIGNAL
};

// Packet structure for radio transmission
struct RadioPacket {
    uint32_t seq_num;
    uint32_t total_packets;
    uint64_t total_size;
    uint64_t chunk_index;
    std::vector<uint8_t> data;

    RadioPacket() : seq_num(0), total_packets(0), total_size(0), chunk_index(0) {}
};

// Get current timestamp with millisecond precision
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

// Log function
inline void logLine(const std::string& prefix, const std::string& msg) {
    std::cout << "[" << prefix << "] [" << getTimestamp() << "ms] " << msg << std::endl;
}
