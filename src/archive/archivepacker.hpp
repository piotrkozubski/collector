#pragma once

#include <fstream>

#include "archive.hpp"
#include "compressor.hpp"

namespace Collector
{

class ArchivePacker : public IArchiveStrategy
{
public:
    explicit ArchivePacker(const std::string& filename,
                           const std::string& baseDir,
                           MetaData&& metaData,
                           bool multiThread);
    ~ArchivePacker();

    void process();
private:
    std::ofstream         _file;
    std::filesystem::path _baseDir;
    Compressor            _compressor;
    MetaData              _metaData;
};
}
