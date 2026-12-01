#include "radio_channel.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <chrono>

RadioChannel::RadioChannel(const ChannelConfig& config)
    : config_(config), rng_(static_cast<unsigned>(std::hash<std::string>{}(
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())))) {}

std::vector<uint8_t> RadioChannel::transmit(const std::vector<uint8_t>& packet) {
    stats_.packets_sent++;

    // Simulate latency
    int actual_latency = config_.latency_ms;
    if (config_.jitter_ms > 0) {
        std::uniform_int_distribution<int> jitter_dist(-config_.jitter_ms, config_.jitter_ms);
        actual_latency += jitter_dist(rng_);
        if (actual_latency < 0) actual_latency = 0;
    }

    // Simulate packet loss
    std::uniform_real_distribution<float> loss_dist(0.0f, 1.0f);
    if (loss_dist(rng_) < config_.packet_loss_rate) {
        stats_.packets_lost++;
        return {}; // Packet lost
    }

    // Apply noise/distortion
    std::vector<uint8_t> result = applyNoise(packet);
    stats_.packets_received++;
    return result;
}

std::vector<uint8_t> RadioChannel::applyNoise(const std::vector<uint8_t>& packet) {
    switch (config_.noise_type) {
        case NoiseType::GAUSSIAN:
            return applyGaussianNoise(packet);
        case NoiseType::IMPULSE:
            return applyImpulseNoise(packet);
        case NoiseType::BURST:
            return applyBurstNoise(packet);
        case NoiseType::INTERFERENCE:
            return applyInterference(packet);
        case NoiseType::ATTENUATION:
            return applyAttenuation(packet);
        default:
            return packet;
    }
}

std::vector<uint8_t> RadioChannel::applyGaussianNoise(const std::vector<uint8_t>& packet) {
    std::vector<uint8_t> result = packet;
    std::normal_distribution<float> dist(0.0f, config_.noise_strength * 30.0f);

    for (size_t i = 0; i < result.size(); i++) {
        float noise = dist(rng_);
        int modified = static_cast<int>(result[i]) + static_cast<int>(noise);
        modified = std::clamp(modified, 0, 255);
        result[i] = static_cast<uint8_t>(modified);
        if (modified != static_cast<int>(packet[i])) {
            stats_.bits_flipped++;
        }
    }
    return result;
}

std::vector<uint8_t> RadioChannel::applyImpulseNoise(const std::vector<uint8_t>& packet) {
    std::vector<uint8_t> result = packet;
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    std::uniform_int_distribution<int> byte_dist(0, static_cast<int>(result.size()) - 1);

    size_t num_impulses = static_cast<size_t>(result.size() * config_.noise_strength * 0.1f);
    for (size_t i = 0; i < num_impulses; i++) {
        int idx = byte_dist(rng_);
        uint8_t impulse = static_cast<uint8_t>(rng_() & 0xFF);
        result[idx] ^= impulse;
        stats_.bits_flipped++;
    }
    return result;
}

std::vector<uint8_t> RadioChannel::applyBurstNoise(const std::vector<uint8_t>& packet) {
    std::vector<uint8_t> result = packet;

    if (config_.noise_strength <= 0.0f) return result;

    // Create one or more bursts of corrupted bytes
    std::uniform_int_distribution<int> start_dist(0, std::max(0, static_cast<int>(result.size()) - 1));
    std::uniform_int_distribution<int> length_dist(1,
        std::min(32, static_cast<int>(result.size())));

    size_t num_bursts = static_cast<size_t>(config_.noise_strength * 3.0f) + 1;
    for (size_t b = 0; b < num_bursts; b++) {
        int start = start_dist(rng_);
        int burst_len = length_dist(rng_);
        for (int i = 0; i < burst_len && (start + i) < static_cast<int>(result.size()); i++) {
            uint8_t noise_byte = static_cast<uint8_t>(rng_() & 0xFF);
            result[start + i] ^= noise_byte;
            stats_.bits_flipped++;
        }
    }
    return result;
}

std::vector<uint8_t> RadioChannel::applyInterference(const std::vector<uint8_t>& packet) {
    std::vector<uint8_t> result = packet;

    // Add periodic interference pattern
    std::uniform_real_distribution<float> amp_dist(0.0f, config_.noise_strength * 50.0f);
    int period = std::max(1, 10 - static_cast<int>(config_.noise_strength * 8.0f));

    for (size_t i = 0; i < result.size(); i++) {
        if (i % period == 0) {
            float interference = amp_dist(rng_);
            int modified = static_cast<int>(result[i]) + static_cast<int>(interference);
            modified = std::clamp(modified, 0, 255);
            if (modified != static_cast<int>(result[i])) {
                stats_.bits_flipped++;
            }
        }
    }
    return result;
}

std::vector<uint8_t> RadioChannel::applyAttenuation(const std::vector<uint8_t>& packet) {
    std::vector<uint8_t> result = packet;
    float attenuation_factor = 1.0f - config_.noise_strength;

    for (size_t i = 0; i < result.size(); i++) {
        result[i] = static_cast<uint8_t>(static_cast<float>(result[i]) * attenuation_factor);
    }
    stats_.bytes_corrupted += static_cast<size_t>(result.size() * config_.noise_strength);
    return result;
}

RadioChannel::ChannelStats RadioChannel::getStats() const {
    return stats_;
}

void RadioChannel::resetStats() {
    stats_ = ChannelStats();
}

std::string RadioChannel::noiseDescription(NoiseType type, float strength) {
    switch (type) {
        case NoiseType::NONE:       return "Без помех";
        case NoiseType::GAUSSIAN:   return "Гауссова белый шум (уровень: " + std::to_string(static_cast<int>(strength * 100)) + "%)";
        case NoiseType::IMPULSE:    return "Импульсные помехи (уровень: " + std::to_string(static_cast<int>(strength * 100)) + "%)";
        case NoiseType::BURST:      return "Пакетные помехи (уровень: " + std::to_string(static_cast<int>(strength * 100)) + "%)";
        case NoiseType::INTERFERENCE: return "Интерференция (уровень: " + std::to_string(static_cast<int>(strength * 100)) + "%)";
        case NoiseType::ATTENUATION: return "Затухание сигнала (уровень: " + std::to_string(static_cast<int>(strength * 100)) + "%)";
        default:                    return "Неизвестный тип";
    }
}
