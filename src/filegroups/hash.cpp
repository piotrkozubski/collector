#include <fstream>
#include <vector>
#include <array>

#include "hash.hpp"
#include "blake3.h"

namespace Collector
{
std::string computeFileHash(const std::filesystem::path& filePath, size_t bufferSize)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Cannot open file: " + std::string(filePath) + "\n");
    }

    blake3_hasher hasher;
    blake3_hasher_init(&hasher);

    std::vector<char> buffer(bufferSize);

    while (file)
    {
        file.read(buffer.data(), buffer.size());
        std::streamsize bytesRead = file.gcount();
        if (bytesRead > 0)
        {
            blake3_hasher_update(&hasher, buffer.data(), static_cast<size_t>(bytesRead));
        }
    }

    std::array<uint8_t, BLAKE3_OUT_LEN> out;
    blake3_hasher_finalize(&hasher, out.data(), out.size());

    // to hex
    std::string hex;
    hex.reserve(out.size() * 2);
    static const char* digits = "0123456789abcdef";
    for (uint8_t b : out) {
        hex.push_back(digits[b >> 4]);
        hex.push_back(digits[b & 0xF]);
    }
    return hex;
}

}
