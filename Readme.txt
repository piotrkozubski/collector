I. prerequisites:

Must be present in the environment:
1) c++ compiler - tested on g++ (Debian 12.2.0-14+deb12u1) 12.2.0,
2) blake3 lib - should be fetched automatically by cmake from github repository
   during building, tested with version 1.8.2,
3) zstd lib installed - tested with version 1.5.4


II. how to build:

cmake -S ./ -B ./build -DCMAKE_BUILD_TYPE=Release

or for SIMD instructions in BLAKE3 lib (AVX2, SSE4.1 Blake3 choose by itself):

cmake -S ./ -B ./build -DUSE_SS41_AVX2_SIMD=ON -DCMAKE_BUILD_TYPE=Release

for debug prints, define DEBUG_INFO:
cmake -S ./ -B ./build -DUSE_SS41_AVX2_SIMD=ON -DCMAKE_BUILD_TYPE=Release -DDEBUG_INFO=1

then: cmake --build build


III. how to run:

Usage:
collector a|e directory file [j]
option:
a           - archive files from directory to binary file
e           - extract files from binary files to directory
directory   - source when archiving/destination when extracting
binary file - destination when archiving/source when extracting
j           - optional flag: if set, using multi-threading

example:
./build/Collector a ~/logs ./logs.bin j
./build/Collector e ~/logs_copy ./logs.bin


IV. what is currently done?:

-   files grouping by its size (unordered_map)
-   hashing only potential duplicates fils (unordered_map) - Blake3 lib used
-   deduplication: streaming comparison when at least 2 files have the same hash
-   streaming compression of unique files with meta data of duplications - zstd
    lib used
-   streaming decompresion (mode 'e') of the file previously created (mode 'a').


V. what can be improved?:

-   small files could be cached - file's data read once for hashing could be
    reused for compression
-   for big files (ex. \> 1GB) partial hash calculating (only part of the file,
    begin and end), then calculate full hash only if more files have the same
    hash,
-   pipeline processing to be consider if more efficient: separated jobs for
    hashing, comparison, compression - depends on the type of target platform
