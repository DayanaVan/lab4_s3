#ifndef SYNC_PRIMITIVES_H
#define SYNC_PRIMITIVES_H

#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <random>
#include <algorithm>
#include <sstream>

using namespace std;

// измерение времени
class StopWatch {
private:
    chrono::time_point<chrono::high_resolution_clock> start_time; // старт
    
public:
    void Start() {
        start_time = chrono::high_resolution_clock::now();
    }
    
    long long Stop() {
        auto end_time = chrono::high_resolution_clock::now();
        return chrono::duration_cast<chrono::microseconds>(end_time - start_time).count();
    }
};

// счетчик одновременного доступа к ресурсу
class Semaphore {
private:
    mutex mtx;
    condition_variable cv; // ожидание освобождения ресурса
    int count; // доступные разрешения
    
public:
    Semaphore(int init_count = 1) : count(init_count) {}
    
    void acquire() {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [this]() { return count > 0; }); 
        count--;
    }
    
    void release() { // освобождение ресурса
        unique_lock<mutex> lock(mtx);
        count++;
        cv.notify_one();
    }
};

// потоки дожидаются друг друга
class Barrier {
private:
    mutex mtx;
    condition_variable cv;
    int total_threads;
    int waiting_threads;
    int generation; // защита от ложных пробуждений
    
public:
    Barrier(int threads) : total_threads(threads), waiting_threads(0), generation(0) {}
    
    void wait() {
        unique_lock<mutex> lock(mtx);
        int gen = generation; // текущая фаза барьера
        
        waiting_threads++;
        
        if (waiting_threads == total_threads) {
            waiting_threads = 0;
            generation++;
            cv.notify_all();
        } else {
            cv.wait(lock, [this, gen]() { return gen != generation; });
        }
    }
};

// ожидание доступа в цикле
class SpinLock {
private:
    atomic_flag flag = ATOMIC_FLAG_INIT; // флаг в сброшенном состоянии
    
public:
    void lock() {
        while (flag.test_and_set(memory_order_acquire)) { // до
            // spinwait
        }
    }
    
    void unlock() {
        flag.clear(memory_order_release); // после
    }
};

// инкапсулируем данные и синхронизацию
template<typename T>
class Monitor {
private:
    mutex mtx;
    condition_variable cv;
    T data; // защищаемые данные
    
public:
    Monitor(const T& initial = T()) : data(initial) {}
    
    template<typename Func>
    auto operation(Func func) -> decltype(func(data)) { 
        unique_lock<mutex> lock(mtx);
        return func(data);
    }
    
    template<typename Func>
    void wait(Func predicate) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [this, &predicate]() { return predicate(data); }); // ждёт, пока условие станет истинным
    }
    
    void notify_one() {
        cv.notify_one();
    }
    
    void notify_all() {
        cv.notify_all();
    }
};

#endif // SYNC_PRIMITIVES_H