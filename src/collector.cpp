
#include <iostream>
#include <vector>
#include <cstring>

#include "archive.hpp"
#include "archivepacker.hpp"
#include "archiveunpacker.hpp"

#include "filegroups.hpp"

using namespace Collector;

namespace
{
auto constexpr argsNumRequired = 4;
void printHelp();
}

int main(int argc, char** argv)
{
    if (argc < argsNumRequired)
    {
        printHelp();
        return 0;
    }

    std::vector<std::string> args(argv, argv + argc);
    auto option  = args[1];
    auto dir     = args[2];
    auto binFile = args[3];
    auto multiThread = false;
    if (argc > argsNumRequired)
    {
        multiThread = (args[4] == "j") ? true : false;
    }

    try
    {
        std::unique_ptr<IArchiveStrategy> archiveStrategy;
        if (option == "a")
        {
            auto sizeGroups = std::move(createSizeGroups(dir));
            auto metaData = std::move(createMetaData(sizeGroups, multiThread));
            archiveStrategy.reset(new ArchivePacker(binFile, dir, std::move(metaData),
                                                    multiThread));
        }
        else if (option == "e")
        {
            archiveStrategy.reset(new ArchiveUnpacker(binFile, dir));
        }
        else
        {
            throw std::runtime_error("Unknown option '" + option + "'\n");
        }
        Archive archive(std::move(archiveStrategy));
        archive.process();
    } catch (std::exception& e)
    {
        std::cout << "Exception caught: " << e.what() << "\n";
    }
	return 0;
}

namespace
{
void printHelp()
{
    std::cout << "Usage:" << "\n";
    std::cout << "collector a|e directory file [j]\n";
    std::cout << "option: \n";
    std::cout << "\t a              archive files from directory to binary file\n";
    std::cout << "\t e              extract files from binary files to directory\n";
    std::cout << "\t directory      source when archiving/destination when extracting\n";
    std::cout << "\t binary file    destination when archiving/source when extracting\n";
    std::cout << "\t j              optional flag: if set, using multi-threading\n";
}
}
