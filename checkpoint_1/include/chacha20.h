#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>

class ChaCha20 {
public:
    static constexpr size_t KEY_SIZE = 32;
    static constexpr size_t NONCE_SIZE = 12;
    static constexpr size_t BLOCK_SIZE = 64;
    static constexpr size_t MAX_COUNTER = 0xFFFFFFFF;

    ChaCha20(const uint8_t* key, size_t key_len,
             const uint8_t* nonce, size_t nonce_len,
             uint32_t initial_counter = 0);

    void encrypt(const uint8_t* input, uint8_t* output, size_t length);
    void decrypt(const uint8_t* input, uint8_t* output, size_t length) {
        encrypt(input, output, length); // ChaCha20 is symmetric
    }

    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& data);
    std::vector<uint8_t> decrypt(const std::vector<uint8_t>& data) {
        return encrypt(data);
    }

    static std::string generateKey();
    static std::string generateNonce();

private:
    std::array<uint32_t, 16> state_;
    uint32_t counter_;

    void quarterRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d);
    void keySched();
    void blockCrypt(uint8_t* output);
};
