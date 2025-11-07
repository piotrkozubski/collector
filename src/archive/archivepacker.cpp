#include "archivepacker.hpp"

#include <iostream>
#include <cstring>


namespace
{
    const size_t dataInputBuffSize = 8 * 1024 * 1024;
}

namespace Collector
{
ArchivePacker::ArchivePacker(const std::string& filename,
                             const std::string& baseDir,
                             MetaData&& metaData,
                             bool multiThread):
        _file(filename, std::ios::binary), _baseDir(baseDir),
        _compressor(_file, multiThread),
        _metaData(std::move(metaData))
{
    if (!_file)
    {
        throw std::runtime_error("Cannot open file " + filename);
    }
}

ArchivePacker::~ArchivePacker()
{
}

void ArchivePacker::process()
{
    std::vector<char> header;
    std::vector<char> data(dataInputBuffSize);

    std::cout << "MetaDataList: number of entries = " << _metaData.size() << "\n";
    size_t totalEntries = _metaData.size();
    _compressor.write(&totalEntries, sizeof(totalEntries));

    for (const auto& entry : _metaData)
    {
        //file header
        std::string name =
                std::filesystem::path(entry.filePath).lexically_relative(_baseDir).string();
        uint32_t nameLen = static_cast<uint32_t>(name.size());
        std::string originName = entry.originPath.size() ?
                std::filesystem::path(entry.originPath).lexically_relative(_baseDir).string() :
                "";
        uint32_t originNameLen = static_cast<uint32_t>(originName.size());
        size_t headerSize = sizeof(size_t) +
                sizeof(nameLen) + nameLen +
                sizeof(originNameLen) + originNameLen +
                sizeof(entry.fileSize);

#if DEBUG_INFO
        std::cout << "base dir = " << _baseDir << ": "
                << name << ", " << originName << ", " << entry.fileSize << "\n";
#endif

        header.resize(headerSize);
        std::memcpy(header.data(), &headerSize, sizeof(headerSize));
        auto offset = sizeof(size_t);
        std::memcpy(header.data() + offset, &nameLen, sizeof(nameLen));
        offset += sizeof(nameLen);
        std::memcpy(header.data() + offset, name.data(), nameLen);
        offset += nameLen;
        std::memcpy(header.data() + offset, &originNameLen, sizeof(originNameLen));
        offset += sizeof(originNameLen);
        std::memcpy(header.data() + offset, originName.data(), originNameLen);
        offset += originNameLen;
        std::memcpy(header.data() + offset,
                    &entry.fileSize, sizeof(entry.fileSize));
        _compressor.write(header.data(), headerSize);

        // unique files
        if (entry.originPath.size() == 0)
        {
            // file data
            std::ifstream fin(entry.filePath, std::ios::binary);
            if (!fin.is_open())
            {
                std::cerr << "Cannot open file: " << entry.filePath << "\n";
                continue;
            }
            while (fin)
            {
                fin.read(data.data(), data.size());
                size_t bytesRead = fin.gcount();
                if (bytesRead == 0)
                {
                    break;
                }
                _compressor.write(data.data(), bytesRead);
            }
        }
    }
    std::cout << "ArchivePacker::process() done!\n";
}

}
