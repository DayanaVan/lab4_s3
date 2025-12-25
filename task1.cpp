#include "task1.h"
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>

// генерация случайного символа
char Task1::GenerateRandomChar() {
    static thread_local mt19937 generator(random_device{}());
    uniform_int_distribution<int> distribution(33, 126); 
    return static_cast<char>(distribution(generator));
}

void Task1::MutexThread(int id, int iterations, string& result, mutex& mtx) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        lock_guard<mutex> lock(mtx); // захватываем
        result += random_char; // добавили в результат
    }
}

void Task1::SemaphoreThread(int id, int iterations, string& result, Semaphore& sem) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        sem.acquire();
        result += random_char;
        sem.release();
    }
}

void Task1::BarrierThread(int id, int iterations, string& result, Barrier& barrier) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        {
            static mutex result_mutex;
            lock_guard<mutex> lock(result_mutex);
            result += random_char;
        }
        
        barrier.wait(); // точка синхронизации
    }
}

void Task1::SpinLockThread(int id, int iterations, string& result, SpinLock& spinlock) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        spinlock.lock();
        result += random_char;
        spinlock.unlock();
    }
}

void Task1::SpinWaitThread(int id, int iterations, string& result, atomic<bool>& flag) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        while (flag.exchange(true, memory_order_acquire)) { // установка флага
            this_thread::yield(); // переводим в состояние ready
        }
        
        result += random_char;
        flag.store(false, memory_order_release); // все предыдущие операции будут видны потокам
    }
}

void Task1::MonitorThread(int id, int iterations, Monitor<string>& monitor) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = GenerateRandomChar();
        
        monitor.operation([random_char](string& str) {
            str += random_char;
        });
    }
}

long long Task1::TestMutex(int num_threads, int iterations) {
    StopWatch timer;
    string result;
    mutex mtx;
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(MutexThread, i, iterations, ref(result), ref(mtx));
    }
    
    for (auto& t : threads) {
        t.join(); // вызывающий поток ждет завершения работы другого
    }
    
    long long elapsed = timer.Stop();
    cout << "Mutex завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

long long Task1::TestSemaphore(int num_threads, int iterations) {
    StopWatch timer;
    string result;
    Semaphore sem(1); 
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(SemaphoreThread, i, iterations, ref(result), ref(sem));
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    long long elapsed = timer.Stop();
    cout << "Semaphore завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

long long Task1::TestBarrier(int num_threads, int iterations) {
    StopWatch timer;
    string result;
    Barrier barrier(num_threads);
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(BarrierThread, i, iterations, ref(result), ref(barrier));
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    long long elapsed = timer.Stop();
    cout << "Barrier завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

long long Task1::TestSpinLock(int num_threads, int iterations) {
    StopWatch timer;
    string result;
    SpinLock spinlock;
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(SpinLockThread, i, iterations, ref(result), ref(spinlock));
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    long long elapsed = timer.Stop();
    cout << "SpinLock завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

long long Task1::TestSpinWait(int num_threads, int iterations) {
    StopWatch timer;
    string result;
    atomic<bool> flag(false);
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(SpinWaitThread, i, iterations, ref(result), ref(flag));
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    long long elapsed = timer.Stop();
    cout << "SpinWait завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

long long Task1::TestMonitor(int num_threads, int iterations) {
    StopWatch timer;
    Monitor<string> monitor("");
    
    timer.Start();
    
    vector<thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(MonitorThread, i, iterations, ref(monitor));
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    string result = monitor.operation([](string& str) { return str; });
    long long elapsed = timer.Stop();
    cout << "Monitor завершён. Результат: " << result.length() 
              << ", Время: " << elapsed << " (мкс)" << endl;
    return elapsed;
}

void Task1::RunAllTests(int num_threads, int iterations) {
    cout << "\nЗапуск сравнения примитивов: " << endl;
    cout << "Потоки: " << num_threads << ", Итераций на поток: " << iterations << endl;
    
    vector<pair<string, long long>> results;
    
    results.emplace_back("Mutex", TestMutex(num_threads, iterations));
    results.emplace_back("Semaphore", TestSemaphore(num_threads, iterations));
    results.emplace_back("Barrier", TestBarrier(num_threads, iterations));
    results.emplace_back("SpinLock", TestSpinLock(num_threads, iterations));
    results.emplace_back("SpinWait", TestSpinWait(num_threads, iterations));
    results.emplace_back("Monitor", TestMonitor(num_threads, iterations));
    
    cout << "\nСводная таблица: " << endl;
    cout << "Примитив\t\tВремя (мкс)" << endl;
    cout << "______________________________" << endl;
    
    for (const auto& [name, time] : results) {
        cout << name;
        if (name.length() < 8) cout << "\t";
        cout << "\t\t" << time << endl;
    }
    
    // самый быстрый примитив
    auto fastest = min_element(results.begin(), results.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; });
    
    cout << "\nСамый быстрый: " << fastest->first 
              << " (" << fastest->second << " мкс)" << endl;
}