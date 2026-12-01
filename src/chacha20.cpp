#include "chacha20.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <cstring>

// ChaCha20 state initialization constants
static const uint32_t CHACHA20_CONSTANTS = 0x61707865; // "expand 32-byte k"

ChaCha20::ChaCha20(const uint8_t* key, size_t key_len,
                   const uint8_t* nonce, size_t nonce_len,
                   uint32_t initial_counter)
    : counter_(initial_counter) {
    std::memset(state_.data(), 0, sizeof(state_));

    // Constants: "expand 32-byte k"
    state_[0] = CHACHA20_CONSTANTS;
    state_[1] = CHACHA20_CONSTANTS + 1;
    state_[2] = CHACHA20_CONSTANTS + 2;
    state_[3] = CHACHA20_CONSTANTS + 3;

    // Key (8 x 32-bit words)
    if (key && key_len >= 32) {
        for (int i = 0; i < 8; i++) {
            state_[4 + i] =
                static_cast<uint32_t>(key[i * 4]) |
                (static_cast<uint32_t>(key[i * 4 + 1]) << 8) |
                (static_cast<uint32_t>(key[i * 4 + 2]) << 16) |
                (static_cast<uint32_t>(key[i * 4 + 3]) << 24);
        }
    }

    // Counter (4 bytes) + Nonce (12 bytes)
    size_t nonce_offset = 0;
    if (key_len >= 4 && key_len < 32) nonce_offset = 4; // padding for short keys

    state_[12] = initial_counter; // 4-byte initial counter

    if (nonce && nonce_len >= 12) {
        for (int i = 0; i < 3; i++) {
            state_[13 + i] =
                static_cast<uint32_t>(nonce[nonce_offset + i * 4]) |
                (static_cast<uint32_t>(nonce[nonce_offset + i * 4 + 1]) << 8) |
                (static_cast<uint32_t>(nonce[nonce_offset + i * 4 + 2]) << 16) |
                (static_cast<uint32_t>(nonce[nonce_offset + i * 4 + 3]) << 24);
        }
    }
}

void ChaCha20::quarterRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) {
    a += b; d ^= a; d = (d << 16) | (d >> 16);
    c += d; b ^= c; b = (b << 12) | (b >> 20);
    a += b; d ^= a; d = (d << 8)  | (d >> 24);
    c += d; b ^= c; b = (b << 7)  | (b >> 25);
}

void ChaCha20::keySched() {
    uint32_t working_state[16];
    std::memcpy(working_state, state_.data(), sizeof(state_));

    for (int i = 0; i < 10; i++) { // 20 rounds = 10 double-rounds
        // Column rounds
        quarterRound(working_state[0], working_state[4], working_state[8],  working_state[12]);
        quarterRound(working_state[1], working_state[5], working_state[9],  working_state[13]);
        quarterRound(working_state[2], working_state[6], working_state[10], working_state[14]);
        quarterRound(working_state[3], working_state[7], working_state[11], working_state[15]);
        // Diagonal rounds
        quarterRound(working_state[0], working_state[5], working_state[10], working_state[15]);
        quarterRound(working_state[1], working_state[6], working_state[11], working_state[12]);
        quarterRound(working_state[2], working_state[7], working_state[8],  working_state[13]);
        quarterRound(working_state[3], working_state[4], working_state[9],  working_state[14]);
    }

    for (int i = 0; i < 16; i++) {
        state_[i] += working_state[i];
    }
}

void ChaCha20::blockCrypt(uint8_t* output) {
    uint32_t working_state[16];
    std::memcpy(working_state, state_.data(), sizeof(state_));
    keySched();

    uint8_t key_stream[64];
    for (int i = 0; i < 16; i++) {
        key_stream[i * 4]     = static_cast<uint8_t>(working_state[i] & 0xFF);
        key_stream[i * 4 + 1] = static_cast<uint8_t>((working_state[i] >> 8) & 0xFF);
        key_stream[i * 4 + 2] = static_cast<uint8_t>((working_state[i] >> 16) & 0xFF);
        key_stream[i * 4 + 3] = static_cast<uint8_t>((working_state[i] >> 24) & 0xFF);
    }

    std::memcpy(output, key_stream, 64);
}

void ChaCha20::encrypt(const uint8_t* input, uint8_t* output, size_t length) {
    size_t offset = 0;
    while (offset < length) {
        // If counter exceeds max, regenerate key schedule
        if (state_[12] >= MAX_COUNTER) {
            keySched();
            state_[12] = 0;
        }

        // Generate keystream block
        uint8_t keystream[64];
        uint32_t current_counter = state_[12];
        state_[12] = current_counter + 1;

        // Copy state for block encryption
        uint32_t working_state[16];
        std::memcpy(working_state, state_.data(), sizeof(state_));
        working_state[12] = current_counter;
        keySched();

        uint8_t ks[64];
        for (int i = 0; i < 16; i++) {
            ks[i * 4]     = static_cast<uint8_t>(working_state[i] & 0xFF);
            ks[i * 4 + 1] = static_cast<uint8_t>((working_state[i] >> 8) & 0xFF);
            ks[i * 4 + 2] = static_cast<uint8_t>((working_state[i] >> 16) & 0xFF);
            ks[i * 4 + 3] = static_cast<uint8_t>((working_state[i] >> 24) & 0xFF);
        }
        std::memcpy(keystream, ks, 64);

        size_t remaining = length - offset;
        size_t block_size = std::min(remaining, static_cast<size_t>(64));

        for (size_t i = 0; i < block_size; i++) {
            output[offset + i] = input[offset + i] ^ keystream[i];
        }

        offset += block_size;
    }
}

std::vector<uint8_t> ChaCha20::encrypt(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> output(data.size());
    encrypt(data.data(), output.data(), data.size());
    return output;
}

std::string ChaCha20::generateKey() {
    std::string key(KEY_SIZE, '\0');
    std::random_device rd;
    for (size_t i = 0; i < KEY_SIZE; i++) {
        key[i] = static_cast<char>(rd() & 0xFF);
    }
    return key;
}

std::string ChaCha20::generateNonce() {
    std::string nonce(NONCE_SIZE, '\0');
    std::random_device rd;
    for (size_t i = 0; i < NONCE_SIZE; i++) {
        nonce[i] = static_cast<char>(rd() & 0xFF);
    }
    return nonce;
}
