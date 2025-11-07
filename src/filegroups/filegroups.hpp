#pragma once

#include <unordered_map>
#include <vector>
#include <filesystem>

namespace Collector
{
using FileSize = size_t;
using FileEntry = std::pair<FileSize, std::filesystem::path>;
using SizeGroups = std::unordered_map<FileSize, std::vector<FileEntry>>;

SizeGroups createSizeGroups(const std::string& dir);

struct FileMetaData
{
    std::string filePath;
    std::string originPath;
    size_t      fileSize;
};
using MetaData = std::vector<FileMetaData>;
MetaData createMetaData(const SizeGroups& sizeGroups, bool multiThread);
}
