#pragma once

#include <string>
#include <filesystem>

namespace Collector
{
    std::string computeFileHash(const std::filesystem::path& filePath,
                                size_t bufferSize = 4 * 1024 * 1024);
}
