#ifndef TASK3_H
#define TASK3_H

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <vector>
#include <memory>
#include <atomic>

using namespace std;

namespace Task3 {

// все решения
class ReadersWriters {
protected:
    mutex mtx;
    condition_variable cv;
    int active_readers = 0;
    int waiting_writers = 0;
    int active_writers = 0;
    
public:
    virtual void start_read() = 0;
    virtual void end_read() = 0;
    virtual void start_write() = 0;
    virtual void end_write() = 0;
    
    virtual void read_data(int id);
    virtual void write_data(int id);
    
    virtual ~ReadersWriters() = default;
    
    // статистика
    struct Stats {
        atomic<int> total_reads{0};
        atomic<int> total_writes{0};
        atomic<int> reader_waits{0};
        atomic<int> writer_waits{0};
    };
    
    Stats stats;
};

// приоритет читателей
class ReadersPriority : public ReadersWriters {
public:
    void start_read() override;
    void end_read() override;
    void start_write() override;
    void end_write() override;
};

// приоритет писателей
class WritersPriority : public ReadersWriters {
private:
    int waiting_readers = 0;
    
public:
    void start_read() override;
    void end_read() override;
    void start_write() override;
    void end_write() override;
};

// честное распределение
class FairSolution : public ReadersWriters {
private:
    bool writer_turn = false;
    int waiting_readers = 0;
    int waiting_writers = 0; 
    
public:
    void start_read() override;
    void end_read() override;
    void start_write() override;
    void end_write() override;
};


enum class AlgorithmType {
    READERS_PRIORITY,
    WRITERS_PRIORITY,
    FAIR_SOLUTION
};


void run();
void run(AlgorithmType type, int num_readers, int num_writers, 
         int read_iterations, int write_iterations);


void print_stats(const ReadersWriters::Stats& stats);
unique_ptr<ReadersWriters> create_algorithm(AlgorithmType type);

} // namespace Task3

#endif // TASK3_H