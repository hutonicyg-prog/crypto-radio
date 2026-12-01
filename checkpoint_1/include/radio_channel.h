#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <random>
#include <functional>

enum class NoiseType {
    NONE,
    GAUSSIAN,
    IMPULSE,
    BURST,
    INTERFERENCE,
    ATTENUATION
};

struct ChannelConfig {
    NoiseType noise_type = NoiseType::NONE;
    float noise_strength = 0.0f;    // 0.0 - 1.0
    float packet_loss_rate = 0.0f;  // 0.0 - 1.0
    float bit_error_rate = 0.0f;    // 0.0 - 1.0
    int latency_ms = 0;             // simulated delay
    int jitter_ms = 0;              // latency variation
    float bandwidth_bps = 9600.0f;  // bits per second (e.g. SX1278 at 9600 bps)
    int packet_size_bytes = 61;     // max payload per packet
};

class RadioChannel {
public:
    explicit RadioChannel(const ChannelConfig& config = ChannelConfig());

    // Process a single packet through the channel (simulate transmission)
    std::vector<uint8_t> transmit(const std::vector<uint8_t>& packet);

    // Get stats
    struct ChannelStats {
        size_t packets_sent = 0;
        size_t packets_received = 0;
        size_t packets_lost = 0;
        size_t bits_flipped = 0;
        size_t bytes_corrupted = 0;
    };

    ChannelStats getStats() const;
    void resetStats();

    // Get description of current noise
    static std::string noiseDescription(NoiseType type, float strength);

private:
    ChannelConfig config_;
    ChannelStats stats_;
    std::mt19937 rng_;

    std::vector<uint8_t> applyNoise(const std::vector<uint8_t>& packet);
    std::vector<uint8_t> applyGaussianNoise(const std::vector<uint8_t>& packet);
    std::vector<uint8_t> applyImpulseNoise(const std::vector<uint8_t>& packet);
    std::vector<uint8_t> applyBurstNoise(const std::vector<uint8_t>& packet);
    std::vector<uint8_t> applyInterference(const std::vector<uint8_t>& packet);
    std::vector<uint8_t> applyAttenuation(const std::vector<uint8_t>& packet);
};
