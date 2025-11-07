#include "compressor.hpp"

#include <iostream>
#include <thread>

namespace
{
    const size_t buffSize = 4 * 1024 * 1024;
}

namespace Collector
{

Compressor::Compressor(std::ofstream& file, bool multiThread, int level) :
        _file(file), _initialized(false),
        _cctx(nullptr),
        _outBuf(ZSTD_compressBound(buffSize))
{
    if (!_file.is_open())
    {
        throw std::runtime_error("Output file for compressor is not open");
    }
    initZstd(multiThread, level);
    _initialized = true;
}

Compressor::~Compressor()
{
    close();
}

void Compressor::write(const void* data, size_t size)
{
    if (!_initialized)
    {
        throw std::runtime_error("Compressor not initialized!");
    }

    ZSTD_inBuffer input = {data, size, 0};
    while (input.pos < input.size)
    {
        ZSTD_outBuffer output = {_outBuf.data(), _outBuf.size(), 0};
        size_t ret = ZSTD_compressStream2(_cctx, &output, &input, ZSTD_e_continue);
        if (ZSTD_isError(ret))
        {
            throw std::runtime_error(ZSTD_getErrorName(ret));
        }
        _file.write(_outBuf.data(), output.pos);
    }
}

void Compressor::close()
{
    if (_initialized)
    {
        ZSTD_inBuffer input = {nullptr, 0, 0 };
        ZSTD_outBuffer output = {_outBuf.data(), _outBuf.size(), 0};
        size_t ret;
        do
        {
            ret = ZSTD_compressStream2(_cctx, &output, &input, ZSTD_e_end);
            if (ZSTD_isError(ret))
            {
                throw std::runtime_error(ZSTD_getErrorName(ret));
            }
            _file.write(_outBuf.data(), output.pos);
            output.pos = 0;
        } while (ret != 0);

        ZSTD_freeCCtx(_cctx);
        _file.flush();
        _initialized = false;
    }
}

void Compressor::initZstd(bool multiThread, int level)
{
    _cctx = ZSTD_createCCtx();
    ZSTD_CCtx_setParameter(_cctx, ZSTD_c_compressionLevel, level);
    if (multiThread)
    {
        auto threadsNum = std::thread::hardware_concurrency() - 1;
        ZSTD_CCtx_setParameter(_cctx, ZSTD_c_nbWorkers, threadsNum);
        ZSTD_CCtx_setParameter(_cctx, ZSTD_c_jobSize, 4 * 1024 * 1024);
        std::cout << "zstd initialized with " << threadsNum << " threads\n";
    }
}

}
