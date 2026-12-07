#include <iostream>
#include <string>
#include <sstream>
#include <set>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <functional>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#endif

#include "ThreadPool.h"

// Номер текущего потока переводим в короткое число, чтобы удобнее смотреть.
static int CurrentThreadId()
{
    size_t id = std::hash<std::thread::id>{}(std::this_thread::get_id());
    return static_cast<int>(id % 100);
}

// Статистика выполнения задач. Нужна, чтобы в конце показать,
// сколько задач выполнено и какие потоки их выполняли.
struct Stats
{
    std::atomic<int> done;
    std::mutex mutex;
    std::set<int> threads;

    Stats() : done(0) {}

    void OnTaskDone()
    {
        std::lock_guard<std::mutex> lock(mutex);
        threads.insert(CurrentThreadId());
        done++;
    }
};

// Класс, метод которого пул будет выполнять в своем потоке по запросу.
class Worker
{
public:
    Worker(const std::wstring& name, Stats* stats) : name_(name), stats_(stats) {}

    // Метод, который выполняется в потоке пула.
    // Имитирует полезную работу: "трудится" случайное время и печатает отчет.
    void DoJob(int taskNumber)
    {
        int workTime = 100 + rand() % 400;
        std::this_thread::sleep_for(std::chrono::milliseconds(workTime));

        std::wstringstream out;
        out << L"Поток #" << CurrentThreadId()
            << L" выполнял задачу " << taskNumber
            << L" (объект \"" << name_
            << L"\", время работы " << workTime << L" мс)";
        PrintLine(out.str());

        stats_->OnTaskDone();
    }

private:
    static void PrintLine(const std::wstring& text)
    {
        static std::mutex consoleMutex;
        std::lock_guard<std::mutex> lock(consoleMutex);
        std::wcout << text << std::endl;
    }

    std::wstring name_;
    Stats* stats_;
};

int main()
{
#ifdef _WIN32
    // Настраиваем вывод русского текста в консоль Windows.
    _setmode(_fileno(stdout), _O_U16TEXT);
#else
    try { std::locale::global(std::locale("")); } catch (...) {}
#endif

    std::srand(static_cast<unsigned>(std::time(nullptr)));

    std::wcout << L"=== Демонстрация класса ThreadPool ===" << std::endl;
    std::wcout << L"Создаем пул из 4 потоков, которые уходят в ожидание" << std::endl << std::endl;

    Stats stats;
    ThreadPool pool(4);

    Worker first(L"Первый", &stats);
    Worker second(L"Второй", &stats);
    Worker third(L"Третий", &stats);

    const int totalTasks = 10;

    std::wcout << L"Отправляем пулу 10 запросов вида \"выполни метод DoJob объекта\"" << std::endl;
    std::wcout << L"Потоков всего 4, поэтому лишние задачи ждут в очереди" << std::endl << std::endl;

    for (int i = 1; i <= totalTasks; i++)
    {
        Worker* object = &first;
        if (i % 3 == 2) object = &second;
        else if (i % 3 == 0) object = &third;

        // Запрос пулу: выполнить метод DoJob у объекта object в его потоке.
        pool.Execute(object, &Worker::DoJob, i);
    }

    // Ждем, пока все задачи закончатся.
    while (stats.done < totalTasks)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    // Итоговая сводка - подтверждение, что пул работал правильно.
    std::wcout << std::endl << L"=== Итоговая сводка ===" << std::endl;
    std::wcout << L"Выполнено задач: " << stats.done << L" из " << totalTasks << std::endl;
    std::wcout << L"Создано потоков в пуле: 4" << std::endl;
    std::wcout << L"Задачи выполняли потоки с номерами:";
    for (std::set<int>::iterator it = stats.threads.begin(); it != stats.threads.end(); ++it)
    {
        std::wcout << L" " << *it;
    }
    std::wcout << std::endl;
    std::wcout << L"Разных потоков: " << stats.threads.size() << L", то есть 10 задач выполнены "
        L"силами 4 заранее созданных потоков" << std::endl;

    return 0;
}
