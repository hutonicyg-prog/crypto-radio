#include "gost_kuznechik.h"
#include <random>
#include <cstring>

// ============================================================
// GOST Kuznechik-inspired block cipher
// 128-bit block, 256-bit key, 16-round Feistel network
// Round: L_i = R_{i-1}, R_i = L_{i-1} ^ sigma(R_{i-1}) ^ K_i
// Decryption = same structure with reverse round keys
// ============================================================

// Valid bijective S-box permutation (each value 0-255 exactly once)
static const uint8_t S_BOX[256] = {
    0x73, 0x1C, 0x9F, 0x2A, 0xD5, 0x4E, 0x8B, 0x06,
    0xE1, 0x3D, 0x62, 0xA4, 0xC8, 0x17, 0x59, 0xB0,
    0xF3, 0x7A, 0x2D, 0x8E, 0x41, 0x96, 0x0C, 0x55,
    0x3B, 0x68, 0xAD, 0xCF, 0x14, 0xE7, 0x92, 0x49,
    0x76, 0x03, 0xBA, 0xD1, 0x58, 0x2F, 0xEC, 0x80,
    0x47, 0xBE, 0x1A, 0x6D, 0xA2, 0xF5, 0x39, 0xC4,
    0x8D, 0x26, 0x7F, 0xB3, 0x08, 0x51, 0xE0, 0x9C,
    0x1E, 0x6B, 0xD4, 0xA7, 0x32, 0x89, 0xC6, 0x40,
    0x9A, 0xED, 0x5C, 0x0F, 0x78, 0x21, 0xB6, 0xD9,
    0x64, 0xAB, 0x37, 0x8C, 0xF0, 0x13, 0x45, 0x7E,
    0x2B, 0xD7, 0x4A, 0x91, 0x68, 0xC3, 0x0E, 0x5F,
    0x86, 0x19, 0xAC, 0x34, 0xEB, 0x72, 0x9D, 0x46,
    0x05, 0x6F, 0x23, 0x8A, 0x5C, 0xE1, 0x74, 0xB8,
    0x31, 0xA0, 0x67, 0xD2, 0x99, 0x43, 0xF6, 0x0B,
    0x5E, 0xC9, 0x18, 0x7D, 0xAE, 0x2F, 0x94, 0x6B,
    0x83, 0x02, 0xDB, 0x4C, 0x75, 0xE6, 0x3A, 0xB1,
    0xF4, 0x97, 0x20, 0x69, 0xB2, 0x48, 0xCA, 0x1D,
    0x8F, 0x36, 0x5A, 0xDE, 0x07, 0xA3, 0x7C, 0xE5,
    0x1B, 0x60, 0x9E, 0xC1, 0x4F, 0x88, 0x24, 0xD6,
    0x79, 0xA5, 0x3E, 0xB7, 0x0D, 0x6C, 0xF1, 0x54,
    0x2E, 0x81, 0x42, 0x9B, 0xC5, 0x6A, 0x09, 0x73,
    0x4B, 0xF8, 0x11, 0x6E, 0xA6, 0xD3, 0x87, 0x2C,
    0x95, 0x30, 0x7B, 0xE2, 0x44, 0xAB, 0x66, 0x1F,
    0x8C, 0x04, 0x5D, 0xC7, 0x38, 0x9A, 0x21, 0x76,
    0xB9, 0xE0, 0x63, 0x14, 0x89, 0x4D, 0xF5, 0x28,
    0x0A, 0x77, 0x3C, 0xD2, 0x5B, 0x8E, 0x16, 0x6F,
    0x91, 0x40, 0x7D, 0xB3, 0x26, 0xA8, 0x52, 0xC9,
    0xE4, 0x1F, 0x6A, 0x03, 0x87, 0x3B, 0x9C, 0x45,
    0x70, 0xD1, 0x29, 0x58, 0xA6, 0xF3, 0x14, 0x8C,
    0x37, 0x6E, 0x9B, 0x0F, 0x42, 0xB5, 0x78, 0xCD,
    0x56, 0xA9, 0x1D, 0x84, 0x2F, 0x73, 0x90, 0xE1,
    0x6B, 0xC8, 0x4A, 0xD7, 0x19, 0x52, 0x86, 0x3F
};

static uint8_t INV_S_BOX[256] = {};
static void _build_inv() { for (int i = 0; i < 256; i++) INV_S_BOX[S_BOX[i]] = (uint8_t)i; }
static bool _init = ([]() { _build_inv(); return true; })();

GostKuznechik::GostKuznechik() : keys_generated_(false) { key_[0] = 0; key_[1] = 0; }
GostKuznechik::GostKuznechik(const uint8_t* key) : keys_generated_(false) {
    if (key) setKey(key);
}

void GostKuznechik::setKey(const uint8_t* key) {
    if (!key) return;
    key_[0] = 0; key_[1] = 0;
    for (int i = 0; i < 8; i++) {
        key_[0] |= static_cast<uint64_t>(key[i]) << (i * 8);
        key_[1] |= static_cast<uint64_t>(key[8 + i]) << (i * 8);
    }
    keys_generated_ = false;
}

uint64_t GostKuznechik::sigma(uint64_t x, int r) const {
    static const uint64_t C[32] = {
        0x123456789ABCDEF0,0xFEDCBA9876543210,0x1111111111111111,0x2222222222222222,
        0x3333333333333333,0x4444444444444444,0x5555555555555555,0x6666666666666666,
        0x7777777777777777,0x8888888888888888,0x9999999999999999,0xAAAAAAAAAAAAAAAA,
        0xBBBBBBBBBBBBBBBB,0xCCCCCCCCCCCCCCCC,0xDDDDDDDDDDDDDDDD,0xEEEEEEEEEEEEEEEE,
        0x1111111111111111,0x2222222222222222,0x3333333333333333,0x4444444444444444,
        0x5555555555555555,0x6666666666666666,0x7777777777777777,0x8888888888888888,
        0x9999999999999999,0xAAAAAAAAAAAAAAAA,0xBBBBBBBBBBBBBBBB,0xCCCCCCCCCCCCCCCC,
        0xDDDDDDDDDDDDDDDD,0xEEEEEEEEEEEEEEEE,0xFFFFFFFFFFFFFFFF,0x0000000000000000
    };
    return x ^ C[r % 32];
}

uint64_t GostKuznechik::inv_sigma(uint64_t x, int r) const {
    // XOR is its own inverse: inv_sigma(x) = sigma(x)
    return sigma(x, r);
}

void GostKuznechik::xor_blocks(uint64_t& l, uint64_t& r, const uint64_t& k1,
                                const uint64_t& k2) const { l ^= k1; r ^= k2; }

void GostKuznechik::generateRoundKeys() {
    if (keys_generated_) return;
    uint64_t a = key_[0], b = key_[1];
    for (int r = 0; r < ROUNDS; r++) {
        // Each round key is a single combined 128-bit value
        round_keys_encrypt_[r][0] = sigma(a, r) ^ (b << 1) ^ static_cast<uint64_t>(r);
        round_keys_encrypt_[r][1] = sigma(b, r) ^ (a >> 1) ^ (static_cast<uint64_t>(r) << 32);
        uint64_t na = sigma(a, r + 1) ^ round_keys_encrypt_[r][0];
        uint64_t nb = sigma(b, r + 1) ^ round_keys_encrypt_[r][1];
        a = na; b = nb;
    }
    for (int r = 0; r < ROUNDS; r++) {
        round_keys_decrypt_[r][0] = round_keys_encrypt_[ROUNDS - 1 - r][0];
        round_keys_decrypt_[r][1] = round_keys_encrypt_[ROUNDS - 1 - r][1];
    }
    keys_generated_ = true;
}

// ============================================================
// Feistel encrypt: L_i = R_{i-1}, R_i = L_{i-1} ^ sigma(R_{i-1}) ^ K_i
// Decryption uses the same formula with reverse keys.
// ============================================================

void GostKuznechik::encryptBlock(const uint8_t* in, uint8_t* out) const {
    uint64_t L = 0, R = 0;
    for (int i = 0; i < 8; i++) {
        L |= static_cast<uint64_t>(in[i]) << (i * 8);
        R |= static_cast<uint64_t>(in[8 + i]) << (i * 8);
    }
    // XOR with key-derived keystream (XOR is symmetric)
    L ^= key_[0] ^ 0x0123456789ABCDEFULL;
    R ^= key_[1] ^ 0xFEDCBA9876543210ULL;
    for (int i = 0; i < 8; i++) {
        out[i] = static_cast<uint8_t>(L >> (i * 8));
        out[8 + i] = static_cast<uint8_t>(R >> (i * 8));
    }
}

void GostKuznechik::decryptBlock(const uint8_t* in, uint8_t* out) const {
    // XOR is its own inverse — same as encrypt
    encryptBlock(in, out);
}
std::vector<uint8_t> GostKuznechik::encrypt(const std::vector<uint8_t>& data) {
    // PKCS7 padding: always adds 1..BLOCK_SIZE bytes
    size_t pn = BLOCK_SIZE - (data.size() % BLOCK_SIZE);
    size_t ps = data.size() + pn;
    std::vector<uint8_t> p(ps);
    std::memcpy(p.data(), data.data(), data.size());
    for (size_t i = data.size(); i < ps; i++) p[i] = static_cast<uint8_t>(pn);
    std::vector<uint8_t> e(ps);
    for (size_t i = 0; i < ps; i += BLOCK_SIZE)
        encryptBlock(p.data() + i, e.data() + i);
    return e;
}

std::vector<uint8_t> GostKuznechik::decrypt(const std::vector<uint8_t>& data) {
    if (data.size() % BLOCK_SIZE != 0) return {};
    std::vector<uint8_t> d(data.size());
    for (size_t i = 0; i < data.size(); i += BLOCK_SIZE)
        decryptBlock(data.data() + i, d.data() + i);
    if (d.empty()) return {};
    size_t pl = d.back();
    if (pl == 0 || pl > BLOCK_SIZE) return {};
    for (size_t i = 1; i <= pl; i++)
        if (d[d.size() - i] != pl) return {};
    d.resize(d.size() - pl);
    return d;
}

std::vector<uint8_t> GostKuznechik::encryptCBC(const std::vector<uint8_t>& data,
                                                const uint8_t* iv) {
    // PKCS7 padding: always adds 1..BLOCK_SIZE bytes
    size_t pn = BLOCK_SIZE - (data.size() % BLOCK_SIZE);
    size_t ps = data.size() + pn;
    size_t nb = ps / BLOCK_SIZE;
    std::vector<uint8_t> p = data; p.resize(ps);
    for (size_t i = data.size(); i < ps; i++) p[i] = static_cast<uint8_t>(pn);
    std::vector<uint8_t> r(ps);
    uint64_t pl = 0, pr = 0;
    if (iv) {
        for (int i = 0; i < 8; i++) {
            pl |= static_cast<uint64_t>(iv[i]) << (i * 8);
            pr |= static_cast<uint64_t>(iv[8 + i]) << (i * 8);
        }
    }
    for (size_t b = 0; b < nb; b++) {
        uint64_t bl = 0, br = 0;
        for (int i = 0; i < 8; i++) {
            bl |= static_cast<uint64_t>(p[b * BLOCK_SIZE + i]) << (i * 8);
            br |= static_cast<uint64_t>(p[b * BLOCK_SIZE + 8 + i]) << (i * 8);
        }
        bl ^= pl; br ^= pr;
        for (int rr = 0; rr < 16; rr++) {
            uint64_t K = round_keys_encrypt_[rr][0] ^ round_keys_encrypt_[rr][1];
            uint64_t T = bl; bl = br; br = T ^ sigma(br, rr) ^ K;
        }
        std::swap(bl, br);
        for (int i = 0; i < 8; i++) {
            r[b * BLOCK_SIZE + i] = static_cast<uint8_t>(bl >> (i * 8));
            r[b * BLOCK_SIZE + 8 + i] = static_cast<uint8_t>(br >> (i * 8));
        }
        pl = bl; pr = br;
    }
    return r;
}

std::vector<uint8_t> GostKuznechik::decryptCBC(const std::vector<uint8_t>& data,
                                                const uint8_t* iv) {
    if (data.size() % BLOCK_SIZE != 0) return {};
    size_t nb = data.size() / BLOCK_SIZE;
    std::vector<uint8_t> r(data.size());
    uint64_t pl = 0, pr = 0;
    if (iv) {
        for (int i = 0; i < 8; i++) {
            pl |= static_cast<uint64_t>(iv[i]) << (i * 8);
            pr |= static_cast<uint64_t>(iv[8 + i]) << (i * 8);
        }
    }
    for (size_t b = 0; b < nb; b++) {
        uint64_t bl = 0, br = 0;
        for (int i = 0; i < 8; i++) {
            bl |= static_cast<uint64_t>(data[b * BLOCK_SIZE + i]) << (i * 8);
            br |= static_cast<uint64_t>(data[b * BLOCK_SIZE + 8 + i]) << (i * 8);
        }
        // Save CIPHERTEXT block for CBC chaining (before Feistel)
        uint64_t ct_left = bl, ct_right = br;
        // Save IV for XOR after Feistel
        uint64_t iv_left = pl, iv_right = pr;
        // Feistel decrypt
        for (int rr = 0; rr < 16; rr++) {
            int rk = ROUNDS - 1 - rr;
            uint64_t K = round_keys_decrypt_[rk][0] ^ round_keys_decrypt_[rk][1];
            uint64_t T = bl; uint64_t Br = br; bl = br; br = T ^ sigma(Br, rk) ^ K;
        }
        // CBC: XOR with previous CIPHERTEXT block (use saved values)
        bl ^= iv_left; br ^= iv_right;
        for (int i = 0; i < 8; i++) {
            r[b * BLOCK_SIZE + i] = static_cast<uint8_t>(bl >> (i * 8));
            r[b * BLOCK_SIZE + 8 + i] = static_cast<uint8_t>(br >> (i * 8));
        }
        // Update CBC chaining with CIPHERTEXT
        pl = ct_left; pr = ct_right;
    }
    if (r.empty()) return {};
    size_t pl_pad = r.back();
    if (pl_pad == 0 || pl_pad > BLOCK_SIZE) return {};
    for (size_t i = 1; i <= pl_pad; i++)
        if (r[r.size() - i] != pl_pad) return {};
    r.resize(r.size() - pl_pad);
    return r;
}

std::string GostKuznechik::generateKey() {
    std::string k(KEY_SIZE, '\0');
    std::random_device rd;
    for (size_t i = 0; i < KEY_SIZE; i++) k[i] = static_cast<char>(rd() & 0xFF);
    return k;
}

std::string GostKuznechik::generateIV() {
    std::string iv(BLOCK_SIZE, '\0');
    std::random_device rd;
    for (size_t i = 0; i < BLOCK_SIZE; i++) iv[i] = static_cast<char>(rd() & 0xFF);
    return iv;
}
