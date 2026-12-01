#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <utility>

struct LZ77Match {
    int offset;   // distance back in buffer
    int length;   // length of match
    int next_char; // literal if length == 0

    LZ77Match() : offset(0), length(0), next_char(-1) {}
    LZ77Match(int off, int len) : offset(off), length(len), next_char(-1) {}
    LZ77Match(int ch) : offset(0), length(0), next_char(ch) {}
};

class LZ77 {
public:
    static constexpr size_t MAX_LOOKAHEAD = 32;
    static constexpr size_t MAX_SEARCH_BUFFER = 4096;

    static std::vector<uint8_t> compress(const std::vector<uint8_t>& input);
    static std::vector<uint8_t> decompress(const std::vector<uint8_t>& compressed);

    // Get stats
    static float compressionRatio(size_t original_size, size_t compressed_size);
};
