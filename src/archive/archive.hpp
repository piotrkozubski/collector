#pragma once

#include <string>
#include <memory>

#include "filegroups.hpp"

namespace Collector
{
class IArchiveStrategy
{
public:
    virtual ~IArchiveStrategy() = default;

    virtual void process() = 0;
};

class Archive
{
public:
    explicit Archive(std::unique_ptr<IArchiveStrategy> strategy)
            : _strategy(std::move(strategy)) {}
    ~Archive()
    {
    }

    void process()
    {
        if (_strategy)
        {
            _strategy->process();
        }
    }

private:
    std::unique_ptr<IArchiveStrategy> _strategy;
};

};
