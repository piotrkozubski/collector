#include "filegroups.hpp"

#include <iostream>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <array>
#include <cassert>
#include <mutex>

#include "hash.hpp"
#include "threadpool.hpp"

namespace
{
constexpr auto maxFileCount = 1048576;

ThreadPool threadPool(std::thread::hardware_concurrency() - 1);
std::mutex hashGroupsMutex;
std::mutex metaDataMutex;

using HashGroups = std::unordered_map<std::string, std::vector<Collector::FileEntry>>;
void delegateCompare(const Collector::FileEntry& ref,
                     const std::vector<Collector::FileEntry>& files,
                     Collector::MetaData& metaData,
                     bool multiThread);
bool compareFiles(const std::filesystem::path& a, const std::filesystem::path& b,
                  size_t bufSize = 2 * 1024 * 1024);
void delegateComputeHash(const Collector::FileEntry& file, HashGroups& hashGroups, bool multiThread);

#if DEBUG_INFO
void printSizeGroupsDebug(const Collector::SizeGroups& sizeGroups);
void printHashGroupsMetaDataDebug(const HashGroups hashGroups,
                                  const Collector::MetaData metaData);
#endif
}

namespace Collector
{
SizeGroups createSizeGroups(const std::string& dir)
{
    SizeGroups sizeGroups;
    sizeGroups.reserve(maxFileCount);

    try
    {
        for (const auto& file : std::filesystem::recursive_directory_iterator(dir))
        {
            if (file.is_regular_file())
            {
                sizeGroups[file.file_size()].emplace_back(FileEntry{file.file_size(), file.path()});
            }
        }
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        std::cerr << "WARNING: exception caught on creating file entry: " << e.what() << "\n";
    }
    assert(sizeGroups.size() > 0);

#if DEBUG_INFO
    printSizeGroupsDebug(sizeGroups);
#endif

    return sizeGroups;
}

MetaData createMetaData(const SizeGroups& sizeGroups, bool multiThread)
{
    MetaData metaData;
    metaData.reserve(maxFileCount);

    HashGroups hashGroups;
    hashGroups.reserve(maxFileCount);

    // HASH
    for (const auto& files : sizeGroups)
    {
        if (files.second.size() == 1)
        {
            // unique file - origin path empty
            metaData.emplace_back(
                    FileMetaData{files.second[0].second, "",
                                 files.second[0].first});
        }
        else // more than 1 file - possible duplicate
        {
            for (const auto& file : files.second)
            {
                delegateComputeHash(file, hashGroups, multiThread);
            }
            if (multiThread)
            {
                threadPool.wait();
            }
        }
    }

    std::cout << "Hashes computed, comparison...\n";

    // COMPARE
    for (auto& [hash, files] : hashGroups)
    {
        const auto& ref = files[0];
        { // critical section for meta data
            std::lock_guard<std::mutex> lock(metaDataMutex);
            // unique file
            if (files.size() < 2)
            {
                metaData.emplace_back(FileMetaData{files[0].second, "", files[0].first});
                continue;
            }

            // first is a reference, let's put it to meta data
            // unique file - origin path empty
            metaData.emplace_back(FileMetaData{ref.second, "", ref.first});
        }

        delegateCompare(ref, files, metaData, multiThread);
    }
    if (multiThread)
    {
        threadPool.wait();
    }

#if DEBUG_INFO
    printHashGroupsMetaDataDebug(hashGroups, metaData);
#endif

    return metaData;
}
}

namespace
{
void delegateCompare(const Collector::FileEntry& ref,
                     const std::vector<Collector::FileEntry>& files,
                     Collector::MetaData& metaData,
                     bool multiThread)
{
    auto task = [&]() {
        bool verified = false;
        for (size_t i = 1; i < files.size(); ++i)
        {
            if (verified == true || compareFiles(ref.second, files[i].second))
            {
                verified = true;
                // duplicate file - ref's path as origin path
                std::lock_guard<std::mutex> lock(metaDataMutex);
                metaData.emplace_back(Collector::FileMetaData{files[i].second, ref.second, ref.first});
            }
            else
            {
                // unique file - origin path empty
                std::lock_guard<std::mutex> lock(metaDataMutex);
                metaData.emplace_back(Collector::FileMetaData{files[i].second, "", files[i].first});
            }
        }
    };
    if (multiThread)
    {
        threadPool.enqueue(task);
    }
    else
    {
        task();
    }
}
bool compareFiles(const std::filesystem::path& a, const std::filesystem::path& b,
                  size_t bufSize)
{
    std::ifstream fa(a, std::ios::binary);
    std::ifstream fb(b, std::ios::binary);
    if (!fa || !fb)
    {
        return false;
    }
#if DEBUG_INFO
    std::cout << "Comparing " << a << " with " << b << "\n";
#endif

    std::vector<char> bufA(bufSize);
    std::vector<char> bufB(bufSize);
    while (fa && fb)
    {
        fa.read(bufA.data(), bufSize);
        fb.read(bufB.data(), bufSize);
        std::streamsize ra = fa.gcount();
        std::streamsize rb = fb.gcount();

        if (ra != rb)
        {
            return false;
        }
        if (!std::equal(bufA.begin(), bufA.begin() + ra, bufB.begin()))
        {
            return false;
        }
    }
    return fa.eof() && fb.eof();
}

void delegateComputeHash(const Collector::FileEntry& file, HashGroups& hashGroups, bool multiThread)
{
    auto task = [&]() {
        auto hash = Collector::computeFileHash(file.second);
        if (!hash.empty())
        {
            std::lock_guard<std::mutex> lock(hashGroupsMutex);
            hashGroups[hash].push_back(file);
        }
    };
    if (multiThread)
    {
        threadPool.enqueue(task);
    }
    else
    {
        task();
    }
}

#if DEBUG_INFO
void printSizeGroupsDebug(const Collector::SizeGroups& sizeGroups)
{
    std::cout << "sizeGrups size = " << sizeGroups.size() << "\n";
    for (const auto& files: sizeGroups)
    {
        std::cout << "sizeGroups element: file size = " << files.first
                << ", num of files: " << files.second.size() << "\n";
        for (const auto& fileEntry : files.second)
        {
            std::cout << "(fileEntry, size = " << fileEntry.first
                    << ", path = " << fileEntry.second << "), ";
        }
        std::cout << "\n";
    }
}

void printHashGroupsMetaDataDebug(const HashGroups hashGroups,
                                  const Collector::MetaData metaData)
{
    std::cout << "Meta data: size = " << metaData.size() << "\n";
    std::cout << "Hash groups: size = " << hashGroups.size() << "\n";
    for (auto& hashEntry : hashGroups)
    {
        std::cout << "hash = " << hashEntry.first
                  << ", files number for this hash: "
                  << hashEntry.second.size() << ", ";
        for (auto& file : hashEntry.second)
        {
            std::cout << "file = " << file.second << ", ";
        }
        std::cout << "\n";
    }
}
#endif
}
