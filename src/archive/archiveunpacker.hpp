#pragma once

#include <fstream>

#include "archive.hpp"
#include "decompressor.hpp"

namespace Collector
{

class ArchiveUnpacker : public IArchiveStrategy
{
public:
    explicit ArchiveUnpacker(const std::string& filename, const std::string& dir);
    ~ArchiveUnpacker();

    void process();
private:
    std::ifstream         _file;
    Decompressor          _decompressor;
    std::filesystem::path _path;
};
}
