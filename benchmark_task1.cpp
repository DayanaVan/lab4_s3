#include <benchmark/benchmark.h>
#include <mutex>
#include <thread>
#include <vector>
#include <random>
#include <string>
#include <atomic>
#include <condition_variable>

static char BM_GenerateChar() {
    static thread_local std::mt19937 gen(std::random_device{}());
    static std::uniform_int_distribution<> dis(33, 126);
    return static_cast<char>(dis(gen));
}

static void BM_Mutex(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        std::string result;
        std::mutex mtx;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                std::lock_guard<std::mutex> lock(mtx);
                result += c;
            }
        };
        
        std::vector<std::thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

static void BM_SpinLock(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        std::string result;
        std::atomic_flag lock = ATOMIC_FLAG_INIT;
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
  
                while (lock.test_and_set(std::memory_order_acquire)) {
                }
                
                result += c;
                
                lock.clear(std::memory_order_release);
            }
        };
        
        std::vector<std::thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

static void BM_AtomicSpin(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        std::string result;
        std::atomic<bool> lock{false};
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                
                while (lock.exchange(true, std::memory_order_acquire)) {
                    std::this_thread::yield();
                }
                
                result += c;
                
                lock.store(false, std::memory_order_release);
            }
        };
        
        std::vector<std::thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

static void BM_Semaphore(benchmark::State& state) {
    const int iterations = 1000;
    
    for (auto _ : state) {
        std::string result;
        std::mutex mtx;
        std::condition_variable cv;
        int count = 1;
        
        auto acquire = [&]() {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [&]() { return count > 0; });
            count--;
        };
        
        auto release = [&]() {
            std::unique_lock<std::mutex> lock(mtx);
            count++;
            cv.notify_one();
        };
        
        auto worker = [&](int id) {
            for (int j = 0; j < iterations; ++j) {
                char c = BM_GenerateChar();
                acquire();
                result += c;
                release();
            }
        };
        
        std::vector<std::thread> threads;
        for (int i = 0; i < state.range(0); ++i) {
            threads.emplace_back(worker, i);
        }
        
        for (auto& t : threads) t.join();
        
        benchmark::DoNotOptimize(result);
    }
    
    state.SetItemsProcessed(state.iterations() * iterations * state.range(0));
}

BENCHMARK(BM_Mutex)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SpinLock)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_AtomicSpin)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Semaphore)->Arg(1)->Arg(2)->Arg(4)->Arg(8)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();