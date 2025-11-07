#include "archiveunpacker.hpp"

#include <iostream>
#include <cstring>

namespace
{
const size_t dataBuffSize = 4 * 1024 * 1024;

void readToFile(Collector::Decompressor& _dec, std::ofstream& outFile, size_t fileSize);
}

namespace Collector
{
ArchiveUnpacker::ArchiveUnpacker(const std::string& filename, const std::string& dir) :
        _file(filename, std::ios::binary), _decompressor(_file), _path(dir)
{
    if (!_file)
    {
        throw std::runtime_error("Cannot open file " + filename);
    }
}

ArchiveUnpacker::~ArchiveUnpacker()
{
}

void ArchiveUnpacker::process()
{
    size_t totalEntries;
    _decompressor.read(&totalEntries, sizeof(size_t));
    std::cout << "totalEntries = " << totalEntries << "\n";

    for (uint32_t i = 0; i < totalEntries; ++i)
    {
        size_t headerSize;
        _decompressor.read(&headerSize, sizeof(headerSize));
        std::vector<char> header(headerSize);
        _decompressor.read(header.data(), headerSize - sizeof(headerSize));

        uint32_t nameLen = *(reinterpret_cast<uint32_t*>(header.data()));
        auto offset = sizeof(nameLen);
        std::string name(header.data() + offset, header.data() + offset + nameLen);

        offset += nameLen;
        uint32_t originNameLen = *(reinterpret_cast<uint32_t*>(header.data() + offset));
        std::string originName;
        offset += sizeof(originNameLen);
        if (originNameLen)
        {
            originName.assign(header.data() + offset, header.data() + offset + originNameLen);
            offset += originNameLen;
        }
        size_t fileSize = *(reinterpret_cast<size_t*>(header.data() + offset));

#if DEBUG_INFO
        std::cout << " headerSize = " << headerSize << "\n";
        std::cout << " nameLen = " << nameLen << "\n";
        std::cout << " name = " << name << "\n";
        std::cout << " originNameLen = " << originNameLen << "\n";
        std::cout << " originName = " << originName << "\n";
        std::cout << " fileSize = " << fileSize << "\n";
#endif

        std::filesystem::path fullPath(std::string(_path) + "/" + name);
        std::filesystem::create_directories(fullPath.parent_path());
        // unique
        if (originNameLen == 0)
        {
            std::ofstream out(fullPath, std::ios::binary);
            if (!out)
            {
                throw std::runtime_error("Cannot open file");
            }
            readToFile(_decompressor, out, fileSize);
        }
        else //duplicate
        {
            std::filesystem::path srcFilePath(std::string(_path) + "/" + originName);
            std::filesystem::copy_file(srcFilePath,
                                       fullPath,
                                       std::filesystem::copy_options::overwrite_existing);
        }
    }
    std::cout << "ArchiveUnpacker::process() done!\n";
}
}

namespace
{
void readToFile(Collector::Decompressor& _dec, std::ofstream& outFile, size_t fileSize)
{
    std::vector<char> buffer(dataBuffSize);
    size_t totalRead = 0;

    while (totalRead < fileSize)
    {
        size_t remaining = fileSize - totalRead;
        size_t toRead = std::min(remaining, dataBuffSize);
        size_t bytesRead = _dec.read(buffer.data(), toRead);
        if (bytesRead == 0)
        {
            std::cerr << "WARNING: 0 bytes read before end of reading!\n";
            break;
        }
        outFile.write(buffer.data(), bytesRead);
        if (!outFile)
        {
            throw std::runtime_error("Writing to file failed");
        }
        totalRead += bytesRead;
    }
#if DEBUG_INFO
    std::cout << "readToFile finished: " << totalRead << " / " << fileSize << " bytes\n";
#endif
}
}
