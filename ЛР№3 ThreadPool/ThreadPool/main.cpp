#include <iostream>
#include <string>
#include <sstream>
#include <atomic>
#include <thread>
#include <chrono>
#include <random>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ThreadPool.h"

// Небольшой класс, метод которого будет выполняться в потоках пула.
// Он просто печатает сообщение и "работает" заданное время.
class Worker
{
public:
    Worker(const std::string& name) : name_(name) {}

    void DoJob(int jobNumber)
    {
        int workTime = 100 + rand() % 400;

        std::this_thread::sleep_for(std::chrono::milliseconds(workTime));

        std::ostringstream out;
        out << "Поток " << GetThreadId()
            << " выполнял задачу " << jobNumber
            << " (объект \"" << name_ << "\", время работы "
            << workTime << " мс)";
        PrintLine(out.str());
    }

private:
    // Номер текущего потока переводим в короткое число, чтобы удобнее смотреть.
    static int GetThreadId()
    {
        size_t id = std::hash<std::thread::id>{}(std::this_thread::get_id());
        return static_cast<int>(id % 100);
    }

    static void PrintLine(const std::string& text)
    {
        static std::mutex consoleMutex;
        std::lock_guard<std::mutex> lock(consoleMutex);
        std::cout << text << std::endl;
    }

    std::string name_;
};

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    setlocale(LC_ALL, "");

    std::cout << "Создаем пул из 4 потоков и ставим в очередь 10 задач" << std::endl;
    std::cout << std::endl;

    ThreadPool pool(4);

    Worker first("Первый");
    Worker second("Второй");
    Worker third("Третий");

    const int totalJobs = 10;
    std::atomic<int> doneJobs(0);

    for (int i = 1; i <= totalJobs; i++)
    {
        Worker* target = &first;
        if (i % 3 == 1) target = &first;
        else if (i % 3 == 2) target = &second;
        else target = &third;

        // Просим пул выполнить метод DoJob нужного объекта в потоке.
        Worker* object = target;
        int number = i;
        pool.Execute([object, number, &doneJobs]()
            {
                object->DoJob(number);
                doneJobs++;
            });
    }

    // Ждем, пока все задачи закончатся.
    while (doneJobs < totalJobs)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::cout << std::endl;
    std::cout << "Все " << totalJobs << " задач выполнены, пул останавливается" << std::endl;

    return 0;
}
