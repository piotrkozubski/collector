#pragma once

#include <vector>
#include <thread>
#include <queue>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <atomic>

class ThreadPool
{
public:
    explicit ThreadPool(size_t threads)
        : _stop(false), _activeTasks(0)
    {
        for (size_t i = 0; i < threads; ++i)
        {
            _workers.emplace_back([this] { this->workerThread(); });
        }
    }

    ~ThreadPool()
    {
        wait();
        {
            std::unique_lock<std::mutex> lock(_queueMutex);
            _stop = true;
        }
        _cv.notify_all();
        for (auto& w : _workers) w.join();
    }

    void enqueue(std::function<void()> func)
    {
        {
            std::unique_lock<std::mutex> lock(_queueMutex);
            _tasks.push(std::move(func));
        }
        _cv.notify_one();
    }

    void wait()
    {
        std::unique_lock<std::mutex> lock(_doneMutex);
        _doneCv.wait(lock, [this] {
            std::lock_guard<std::mutex> qlock(_queueMutex);
            return _tasks.empty() && _activeTasks == 0;
        });
    }

private:
    void workerThread()
    {
        while (true)
        {
            std::function<void()> task;

            {
                std::unique_lock<std::mutex> lock(_queueMutex);
                _cv.wait(lock, [this] { return _stop || !_tasks.empty(); });
                if (_stop && _tasks.empty())
                {
                    return;
                }

                task = std::move(_tasks.front());
                _tasks.pop();
                ++_activeTasks;
            }

            task();

            {
                std::lock_guard<std::mutex> lock(_doneMutex);
                --_activeTasks;
            }
            _doneCv.notify_all();
        }
    }

    bool _stop;
    std::vector<std::thread> _workers;
    std::queue<std::function<void()>> _tasks;

    std::mutex _queueMutex;
    std::condition_variable _cv;

    std::mutex _doneMutex;
    std::condition_variable _doneCv;
    std::atomic<size_t> _activeTasks;
};
