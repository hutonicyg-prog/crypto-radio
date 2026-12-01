#include "lz77.h"
#include <algorithm>
#include <cstring>

std::vector<uint8_t> LZ77::compress(const std::vector<uint8_t>& input) {
    if (input.empty()) return {};

    size_t input_size = input.size();
    size_t pos = 0;
    std::vector<uint8_t> output;

    // Reserve space: each tag is 3 bytes (offset high byte, offset low byte + length, next char)
    output.reserve(input_size + input_size / 4);

    while (pos < input_size) {
        int best_offset = 0;
        int best_length = 0;
        int search_end = std::max(0, static_cast<int>(pos) - static_cast<int>(MAX_SEARCH_BUFFER));

        // Search for longest match in search buffer
        for (int scan = search_end; scan < static_cast<int>(pos); scan++) {
            int length = 0;
            while (length < static_cast<int>(MAX_LOOKAHEAD) &&
                   (pos + length) < input_size &&
                   input[scan + length] == input[pos + length]) {
                length++;
            }

            // Need at least 3 bytes to make a match worth it
            if (length >= 3 && length > best_length) {
                best_length = length;
                best_offset = static_cast<int>(pos) - scan;
            }
        }

        if (best_length >= 3) {
            // Output match tag: (offset >> 4), ((offset & 0xF) << 4) | (length >> 2),
            //                   ((length & 0x3) << 6) | next_char
            if (pos + best_length < input_size) {
                int next_char = input[pos + best_length];
                uint8_t tag1 = static_cast<uint8_t>(best_offset >> 4);
                uint8_t tag2 = static_cast<uint8_t>(((best_offset & 0xF) << 4) | (best_length >> 2));
                uint8_t tag3 = static_cast<uint8_t>(((best_length & 0x3) << 6) | (next_char & 0x3F));
                output.push_back(tag1);
                output.push_back(tag2);
                output.push_back(tag3);
                pos += best_length + 1;
            } else {
                // No next char available, output as literal
                uint8_t tag1 = 0xFF;
                uint8_t tag2 = 0xFF;
                uint8_t tag3 = input[pos];
                output.push_back(tag1);
                output.push_back(tag2);
                output.push_back(tag3);
                pos++;
            }
        } else {
            // Output literal
            uint8_t tag1 = 0xFF;
            uint8_t tag2 = 0xFF;
            uint8_t tag3 = input[pos];
            output.push_back(tag1);
            output.push_back(tag2);
            output.push_back(tag3);
            pos++;
        }
    }

    return output;
}

std::vector<uint8_t> LZ77::decompress(const std::vector<uint8_t>& compressed) {
    if (compressed.empty()) return {};

    std::vector<uint8_t> output;
    output.reserve(compressed.size() * 2);
    size_t pos = 0;

    while (pos + 3 <= compressed.size()) {
        uint8_t tag1 = compressed[pos];
        uint8_t tag2 = compressed[pos + 1];
        uint8_t tag3 = compressed[pos + 2];
        pos += 3;

        if (tag1 == 0xFF && tag2 == 0xFF) {
            // Literal
            output.push_back(tag3);
        } else {
            // Match
            int offset = (tag1 << 4) | (tag2 >> 4);
            int length = (tag2 & 0xF) << 2 | (tag3 >> 6);
            int next_char = tag3 & 0x3F;

            if (length == 0) {
                // Invalid match, treat as literal
                output.push_back(tag3);
            } else {
                // Copy from output buffer (handle overlapping matches)
                for (int i = 0; i < length; i++) {
                    output.push_back(output[output.size() - offset]);
                }
                output.push_back(static_cast<uint8_t>(next_char));
            }
        }
    }

    return output;
}

float LZ77::compressionRatio(size_t original_size, size_t compressed_size) {
    if (original_size == 0) return 0.0f;
    return static_cast<float>(compressed_size) / static_cast<float>(original_size);
}
