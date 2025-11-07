#pragma once

#include <filesystem>
#include <fstream>
#include <vector>

#include <zstd.h>

namespace Collector
{

class Compressor
{
public:
    explicit Compressor(std::ofstream& file, bool multiThread, int level = 3);
    ~Compressor();

    Compressor(const Compressor&) = delete;
    Compressor& operator=(const Compressor&) = delete;
    Compressor(Compressor&&) = delete;
    Compressor& operator=(Compressor&&) = delete;

    void write(const void* data, size_t size);
    void close();

private:
    std::ofstream&    _file;
    bool              _initialized;
    ZSTD_CCtx*        _cctx;
    std::vector<char> _outBuf;

    void initZstd(bool multiThread, int level);
};
}
