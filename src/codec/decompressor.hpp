#pragma once

#include <filesystem>
#include <fstream>
#include <vector>

#include <zstd.h>

namespace Collector
{

class Decompressor
{
public:
    explicit Decompressor(std::ifstream& file);
    ~Decompressor();

    Decompressor(const Decompressor&) = delete;
    Decompressor& operator=(const Decompressor&) = delete;
    Decompressor(Decompressor&&) = delete;
    Decompressor& operator=(Decompressor&&) = delete;

    size_t read(void* dst, size_t requested);
    void close();

private:
    std::ifstream&    _file;
    ZSTD_DCtx*        _dctx;
    std::vector<char> _inBuf;
    std::vector<char> _outBuf;
    ZSTD_inBuffer     _in;
    ZSTD_outBuffer    _out;
    size_t            _outProduced = 0;
    bool              _initialized;
};
}
