#include <benchmark/benchmark.h>
#include <mutex>
#include <thread>
#include <vector>
#include <random>
#include <string>
#include <atomic>
#include <condition_variable>
#include <semaphore>
#include <barrier>

using namespace std;

// Генерация случайного символа
static char BM_GenerateChar() {
    static thread_local mt19937 gen(random_device{}());
    static uniform_int_distribution<> dis(33, 126);
    return static_cast<char>(dis(gen));
}

// 1. Мьютекс
static void BM_Mutex(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        string result;
        mutex mtx;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                lock_guard<mutex> lock(mtx);
                result += c;
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

// 2. Спинлок
static void BM_SpinLock(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        string result;
        atomic_flag lock = ATOMIC_FLAG_INIT;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
  
                while (lock.test_and_set(memory_order_acquire)) {
                    // busy-wait
                }
                
                result += c;
                
                lock.clear(memory_order_release);
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

// 3. Monitor Pattern 
class StringMonitor {
private:
    string data_;
    mutable mutex mtx_;  // mutable позволяет изменять в константных методах
    
public:
    void append(char c) {
        lock_guard<mutex> lock(mtx_);
        data_ += c;
    }
    
    string get() const {
        lock_guard<mutex> lock(mtx_);
        return data_;
    }
};

static void BM_Monitor(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        StringMonitor monitor;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                monitor.append(c);
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(monitor.get());
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

// 4. Semaphore
static void BM_Semaphore(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        string result;
        binary_semaphore sem{1};
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                sem.acquire();
                result += c;
                sem.release();
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

// 5. SpinWait 
class SpinWaitLock {
private:
    atomic<bool> locked{false};
    
public:
    void lock() {
        for (int spin_count = 0; ; ++spin_count) {
            if (!locked.exchange(true, memory_order_acquire)) {
                return;
            }
            
            if (spin_count < 10) {
                asm volatile("pause" ::: "memory");
            } else if (spin_count < 20) {
                this_thread::yield();
            } else {
                this_thread::sleep_for(chrono::microseconds(1));
            }
        }
    }
    
    void unlock() {
        locked.store(false, memory_order_release);
    }
};

static void BM_SpinWait(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        string result;
        SpinWaitLock spinlock;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                spinlock.lock();
                result += c;
                spinlock.unlock();
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

// 6. Barrier
static void BM_Barrier(benchmark::State& state) {
    const int iterations = 100;
    const int thread_count = state.range(0);
    
    for (auto _ : state) {
        vector<string> thread_results(thread_count);
        barrier sync_point(thread_count);
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                // Каждый поток генерирует свою строку
                string local_result;
                for (int k = 0; k < 10; ++k) {
                    local_result += BM_GenerateChar();
                }
                thread_results[id] += local_result;
                
                // Синхронизация всех потоков
                sync_point.arrive_and_wait();
                
                // После барьера все потоки продолжают
                benchmark::DoNotOptimize(thread_results);
            }
        };
        
        vector<thread> threads;
        for (int i = 0; i < thread_count; ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        // Объединяем все результаты
        string final_result;
        for (const auto& s : thread_results) {
            final_result += s;
        }
        benchmark::DoNotOptimize(final_result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * 10 * state.range(0));
}

BENCHMARK(BM_Mutex)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SpinLock)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Monitor)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Semaphore)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SpinWait)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Barrier)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();
