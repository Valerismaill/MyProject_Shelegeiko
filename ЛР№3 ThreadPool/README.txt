Лабораторная работа №3. Многозадачность
Переносимый класс ThreadPool

Как запустить в Visual Studio:
1. Открыть файл ThreadPool.sln (Visual Studio 2019/2022).
2. Собрать решение (Ctrl+Shift+B) и запустить (Ctrl+F5).
3. Программа создаст пул из 4 потоков и выполнит в них 10 задач.

Как собрать на Linux (доп. задание - переносимость):
1. В папке проекта выполнить: make
2. Запустить: ./ThreadPool

Файлы:
- ThreadPool/ThreadPool.h - переносимый класс ThreadPool
- ThreadPool/main.cpp     - демонстрация работы пула
- ThreadPool.sln          - решение для Visual Studio
- Makefile                - сборка на Linux
