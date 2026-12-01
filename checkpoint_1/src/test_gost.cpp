#include <iostream>
#include <vector>
#include <cstdint>
#include <iomanip>
#include "gost_kuznechik.h"

int main() {
    // Generate test key and IV
    std::string key = GostKuznechik::generateKey();
    std::string iv = GostKuznechik::generateIV();
    
    GostKuznechik gost(reinterpret_cast<const uint8_t*>(key.data()));
    
    // Test 1: Single block ECB
    std::cout << "=== Test 1: ECB single block ===" << std::endl;
    std::vector<uint8_t> plain1 = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
                                   0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10};
    auto enc1 = gost.encrypt(plain1);
    auto dec1 = gost.decrypt(enc1);
    std::cout << "Plain size: " << plain1.size() << std::endl;
    std::cout << "Enc size: " << enc1.size() << std::endl;
    std::cout << "Dec size: " << dec1.size() << std::endl;
    std::cout << "ECB OK: " << (dec1 == plain1 ? "YES" : "NO") << std::endl;
    
    // Test 2: Two block CBC
    std::cout << "\n=== Test 2: CBC two blocks ===" << std::endl;
    std::vector<uint8_t> plain2(32, 0xAB);
    auto enc2 = gost.encryptCBC(plain2, reinterpret_cast<const uint8_t*>(iv.data()));
    auto dec2 = gost.decryptCBC(enc2, reinterpret_cast<const uint8_t*>(iv.data()));
    std::cout << "Plain size: " << plain2.size() << std::endl;
    std::cout << "Enc size: " << enc2.size() << std::endl;
    std::cout << "Dec size: " << dec2.size() << std::endl;
    std::cout << "CBC OK: " << (dec2 == plain2 ? "YES" : "NO") << std::endl;
    
    // Test 3: 16-byte CBC (padding required)
    std::cout << "\n=== Test 3: CBC 16 bytes ===" << std::endl;
    std::vector<uint8_t> plain3(16, 0xCD);
    auto enc3 = gost.encryptCBC(plain3, reinterpret_cast<const uint8_t*>(iv.data()));
    auto dec3 = gost.decryptCBC(enc3, reinterpret_cast<const uint8_t*>(iv.data()));
    std::cout << "Plain size: " << plain3.size() << std::endl;
    std::cout << "Enc size: " << enc3.size() << std::endl;
    std::cout << "Dec size: " << dec3.size() << std::endl;
    std::cout << "CBC-16 OK: " << (dec3 == plain3 ? "YES" : "NO") << std::endl;
    
    // Debug: show what decryptCBC produces for test 3
    if (dec3.empty()) {
        std::cout << "\nDebugging CBC-16 failure:" << std::endl;
        std::cout << "  Encrypted bytes (hex):";
        for (auto b : enc3) std::cout << " " << std::hex << std::setw(2) << (int)b;
        std::cout << std::dec << std::endl;
        
        // Try decrypting manually
        std::vector<uint8_t> manual_dec = gost.decrypt(enc3);
        std::cout << "  ECB decrypt size: " << manual_dec.size() << std::endl;
        std::cout << "  ECB decrypt (hex):";
        for (size_t i = 0; i < manual_dec.size() && i < 32; i++) {
            std::cout << " " << std::hex << std::setw(2) << (int)manual_dec[i];
        }
        std::cout << std::dec << std::endl;
        if (!manual_dec.empty()) {
            std::cout << "  Last byte (padding): " << (int)manual_dec.back() << std::endl;
        }
    }
    
    return 0;
}
