#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <array>

class GostKuznechik {
public:
    static constexpr size_t KEY_SIZE = 32;
    static constexpr size_t BLOCK_SIZE = 16;
    static constexpr size_t ROUNDS = 32;

    GostKuznechik();
    explicit GostKuznechik(const uint8_t* key);

    void setKey(const uint8_t* key);
    void encryptBlock(const uint8_t* in, uint8_t* out) const;
    void decryptBlock(const uint8_t* in, uint8_t* out) const;

    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& data);
    std::vector<uint8_t> decrypt(const std::vector<uint8_t>& data);

    // CBC mode
    std::vector<uint8_t> encryptCBC(const std::vector<uint8_t>& data,
                                    const uint8_t* iv);
    std::vector<uint8_t> decryptCBC(const std::vector<uint8_t>& data,
                                    const uint8_t* iv);

    static std::string generateKey();
    static std::string generateIV();

private:
    std::array<uint64_t, 2> key_;
    std::array<uint64_t, 2> round_keys_encrypt_[ROUNDS];
    std::array<uint64_t, 2> round_keys_decrypt_[ROUNDS];
    bool keys_generated_ = false;

    void generateRoundKeys();

    uint64_t f_gost(uint64_t x) const;
    uint64_t inv_f_gost(uint64_t x) const;
    uint64_t sigma(uint64_t x, int shift) const;
    uint64_t inv_sigma(uint64_t x, int shift) const;
    void xor_blocks(uint64_t& left, uint64_t& right,
                    const uint64_t& k1, const uint64_t& k2) const;
};
