#include "decompressor.hpp"

#include <iostream>
#include <cstring>

namespace
{
    const size_t buffSize = 4 * 1024 * 1024;      // 4 MB
}

namespace Collector
{

Decompressor::Decompressor(std::ifstream& file) :
        _file(file),
        _dctx(ZSTD_createDCtx()),
        _inBuf(buffSize),
        _outBuf(buffSize)
{
    if (!_file.is_open())
    {
        throw std::runtime_error("Decompressor: Cannot open file");
    }
    if (!_dctx)
    {
        throw std::runtime_error("Decompressor: could not initialize");
    }

    _in.src = _inBuf.data();
    _in.size = 0;
    _in.pos = 0;
    _out.dst = _outBuf.data();
    _out.size = _outBuf.size();
    _out.pos = 0;
    _initialized = true;
}

Decompressor::~Decompressor()
{
    close();
}


void Decompressor::close()
{
    if (_initialized)
    {
        ZSTD_freeDCtx(_dctx);
        _initialized = false;
    }
}

size_t Decompressor::read(void* dst, size_t requested)
{
    char* outPtr = static_cast<char*>(dst);
    size_t totalCopied = 0;

    while (totalCopied < requested)
    {
        if (_out.pos < _outProduced)
        {
            size_t available = _outProduced - _out.pos;
            size_t toCopy = std::min(requested - totalCopied, available);
            std::memcpy(outPtr + totalCopied, static_cast<char*>(_out.dst) + _out.pos, toCopy);
            _out.pos += toCopy;
            totalCopied += toCopy;
            if (totalCopied == requested)
            {
                return totalCopied;
            }
        }

        if (_in.pos == _in.size)
        {
            _file.read(_inBuf.data(), _inBuf.size());
            _in.size = _file.gcount();
            _in.pos = 0;
            if (_in.size == 0)
            {
                break;
            }
        }

        _out.pos = 0;
        _out.dst = _outBuf.data();
        _out.size = _outBuf.size();

        size_t ret = ZSTD_decompressStream(_dctx, &_out, &_in);
        if (ZSTD_isError(ret))
        {
            throw std::runtime_error("Decompression failed - " +
                                     std::string(ZSTD_getErrorName(ret)));
        }

        _outProduced = _out.pos;
        _out.pos = 0;
    }

    return totalCopied;
}

}
