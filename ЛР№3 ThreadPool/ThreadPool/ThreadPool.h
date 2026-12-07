#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <vector>
#include <queue>

// Переносимый класс ThreadPool.
// Пул содержит несколько рабочих потоков, которые находятся в ожидании.
// Пулу можно отправить запрос выполнить некоторый метод некоторого объекта
// в потоке. Для выполнения запроса пул подключает свободный поток.
class ThreadPool
{
public:
    // В конструкторе создаем заданное количество потоков.
    explicit ThreadPool(size_t threadCount = 4)
    {
        for (size_t i = 0; i < threadCount; i++)
        {
            workers_.emplace_back(&ThreadPool::WorkerLoop, this);
        }
    }

    // В деструкторе останавливаем потоки и дожидаемся их завершения.
    // Потоки сначала дорабатывают все задачи из очереди, потом выходят.
    ~ThreadPool()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        condition_.notify_all();
        for (size_t i = 0; i < workers_.size(); i++)
        {
            workers_[i].join();
        }
    }

    // Добавить задачу в очередь. Свободный поток заберет ее сам.
    void Execute(std::function<void()> task)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            tasks_.push(task);
        }
        condition_.notify_one();
    }

    // Запрос пулу: выполнить метод method у объекта obj с аргументом arg.
    // Задача оформляется через std::bind и попадает в общую очередь.
    template <typename T>
    void Execute(T* obj, void (T::*method)(int), int arg)
    {
        Execute(std::bind(method, obj, arg));
    }

private:
    // Тело рабочего потока. В цикле ждем задачу, выполняем ее и снова ждем.
    void WorkerLoop()
    {
        while (true)
        {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                condition_.wait(lock, [this]() { return stop_ || !tasks_.empty(); });

                if (stop_ && tasks_.empty())
                {
                    return;
                }
                task = tasks_.front();
                tasks_.pop();
            }
            task();
        }
    }

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable condition_;
    bool stop_ = false;
};
