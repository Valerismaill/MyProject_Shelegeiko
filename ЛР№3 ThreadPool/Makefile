CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread

all: ThreadPool

ThreadPool: ThreadPool/main.cpp ThreadPool/ThreadPool.h
	$(CXX) $(CXXFLAGS) ThreadPool/main.cpp -o ThreadPool

clean:
	rm -f ThreadPool
