#ifndef TASK1_H
#define TASK1_H

#include "sync_primitives.h"
#include <vector>
#include <string>

class Task1 {
public:
    // запуск тестов
    static void RunAllTests(int num_threads = 4, int iterations = 10000);
    
    // отдельные тесты
    static long long TestMutex(int num_threads, int iterations);
    static long long TestSemaphore(int num_threads, int iterations);
    static long long TestBarrier(int num_threads, int iterations);
    static long long TestSpinLock(int num_threads, int iterations);
    static long long TestSpinWait(int num_threads, int iterations);
    static long long TestMonitor(int num_threads, int iterations);
    
private:
    // генерация символа
    static char GenerateRandomChar();
    
    // примитивы
    static void MutexThread(int id, int iterations, string& result, mutex& mtx);
    static void SemaphoreThread(int id, int iterations, string& result, Semaphore& sem);
    static void BarrierThread(int id, int iterations, string& result, Barrier& barrier);
    static void SpinLockThread(int id, int iterations, string& result, SpinLock& spinlock);
    static void SpinWaitThread(int id, int iterations, string& result, atomic<bool>& flag);
    static void MonitorThread(int id, int iterations, Monitor<string>& monitor);
};

#endif // TASK1_H