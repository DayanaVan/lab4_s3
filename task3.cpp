#include "task3.h"
#include <iostream>
#include <random>
#include <iomanip>

namespace Task3 {

void ReadersWriters::read_data(int id) {
    // имитация чтения
    this_thread::sleep_for(chrono::milliseconds(50 + rand() % 50)); // приостановить выполнение потока
    stats.total_reads++;
    
    lock_guard<mutex> lock(mtx);
    cout << "[Читатель " << id << "] читает. Активных читателей: " 
              << active_readers << endl;
}

void ReadersWriters::write_data(int id) {
    // имитация записи
    this_thread::sleep_for(chrono::milliseconds(100 + rand() % 100));
    stats.total_writes++;
    
    lock_guard<mutex> lock(mtx);
    cout << "[Писатель " << id << "] пишет. Активных писателей: " 
              << active_writers << endl;
}

// приоритет читателей
void ReadersPriority::start_read() {
    unique_lock<mutex> lock(mtx);
    if (active_writers > 0 || waiting_writers > 0) {
        stats.reader_waits++;
    }
    active_readers++;
}

void ReadersPriority::end_read() {
    unique_lock<mutex> lock(mtx);
    active_readers--;
    if (active_readers == 0) { // последний читатель ушел
        cv.notify_all();
    }
}

void ReadersPriority::start_write() {
    unique_lock<mutex> lock(mtx);
    waiting_writers++;
    stats.writer_waits++;
    
    cv.wait(lock, [this]() { // ждем
        return active_readers == 0 && active_writers == 0; 
    });
    
    waiting_writers--;
    active_writers = 1;
}

void ReadersPriority::end_write() {
    unique_lock<mutex> lock(mtx);
    active_writers = 0;
    cv.notify_all();
}

// приоритет писателей
void WritersPriority::start_read() {
    unique_lock<mutex> lock(mtx);
    waiting_readers++;
    stats.reader_waits++;
    
    cv.wait(lock, [this]() { 
        return active_writers == 0 && waiting_writers == 0; 
    });
    
    waiting_readers--;
    active_readers++;
}

void WritersPriority::end_read() { // дать шанс писателю
    unique_lock<mutex> lock(mtx);
    active_readers--;
    if (active_readers == 0 && waiting_writers > 0) {
        cv.notify_all();
    }
}

void WritersPriority::start_write() {
    unique_lock<mutex> lock(mtx);
    waiting_writers++;
    stats.writer_waits++;
    
    cv.wait(lock, [this]() { 
        return active_readers == 0 && active_writers == 0; 
    });
    
    waiting_writers--;
    active_writers = 1;
}

void WritersPriority::end_write() {
    unique_lock<mutex> lock(mtx);
    active_writers = 0;
    cv.notify_all();
}

// честное распределение
void FairSolution::start_read() {
    unique_lock<mutex> lock(mtx);
    waiting_readers++;
    
    // ожидание
    cv.wait(lock, [this]() { 
        return active_writers == 0 && (waiting_writers == 0 || !writer_turn); 
    });
    
    waiting_readers--;
    active_readers++;
    
    // счетчик ожиданий
    if (waiting_writers > 0 || writer_turn) {
        stats.reader_waits++;
    }
}

void FairSolution::end_read() {
    unique_lock<mutex> lock(mtx);
    active_readers--;
    
    if (active_readers == 0 && waiting_writers > 0) {
        writer_turn = true;
        cv.notify_one(); // будим одного писателя
    }
}

void FairSolution::start_write() {
    unique_lock<mutex> lock(mtx);
    waiting_writers++;
    stats.writer_waits++;
    
    cv.wait(lock, [this]() { 
        return active_readers == 0 && active_writers == 0 && writer_turn; 
    });
    
    waiting_writers--;
    active_writers = 1;
}

void FairSolution::end_write() {
    unique_lock<mutex> lock(mtx);
    active_writers = 0;
    
    // кого будить дальше
    if (waiting_readers > 0) {
        // приоритет читателям
        writer_turn = false;
        cv.notify_all();
    }
    else if (waiting_writers > 0) {
        // если читателей нет, но есть писатели
        writer_turn = true;
        cv.notify_one(); 
    }
}

unique_ptr<ReadersWriters> create_algorithm(AlgorithmType type) {
    switch(type) {
        case AlgorithmType::READERS_PRIORITY:
            return make_unique<ReadersPriority>();
        case AlgorithmType::WRITERS_PRIORITY:
            return make_unique<WritersPriority>();
        case AlgorithmType::FAIR_SOLUTION:
            return make_unique<FairSolution>();
        default:
            return make_unique<ReadersPriority>();
    }
}

void print_stats(const ReadersWriters::Stats& stats) {
    cout << "\nСтатистика:\n";
    cout << "Всего операций чтения: " << stats.total_reads << "\n";
    cout << "Всего операций записи: " << stats.total_writes << "\n";
    cout << "Читателей ждало: " << stats.reader_waits << "\n";
    cout << "Писателей ждало: " << stats.writer_waits << "\n";
    cout << "_________________________________\n";
}

// читатель
void reader_thread(ReadersWriters& rw, int id, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        rw.start_read();
        rw.read_data(id);
        rw.end_read();
        
        // случайная пауза между чтениями
        this_thread::sleep_for(
            chrono::milliseconds(30 + rand() % 70)
        );
    }
}

// писатель
void writer_thread(ReadersWriters& rw, int id, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        rw.start_write();
        rw.write_data(id);
        rw.end_write();
        
        // случайная пауза 
        this_thread::sleep_for(
            chrono::milliseconds(80 + rand() % 120)
        );
    }
}

// запуск
void run(AlgorithmType type, int num_readers, int num_writers, 
         int read_iterations, int write_iterations) {
    
    cout << "\nЗадача 3: Писатели-читатели\n";
    
    // Выбор алгоритма
    string algorithm_name;
    switch(type) {
        case AlgorithmType::READERS_PRIORITY:
            algorithm_name = "Приоритет читателей";
            break;
        case AlgorithmType::WRITERS_PRIORITY:
            algorithm_name = "Приоритет писателей";
            break;
        case AlgorithmType::FAIR_SOLUTION:
            algorithm_name = "Честное распределение (FIFO)";
            break;
    }
    
    cout << "Алгоритм: " << algorithm_name << "\n";
    cout << "Читателей: " << num_readers 
              << " (по " << read_iterations << " чтений каждый)\n";
    cout << "Писателей: " << num_writers 
              << " (по " << write_iterations << " записей каждый)\n";
    cout << "_____________________________________\n\n";
    
    auto rw = create_algorithm(type);
    vector<thread> threads;
    
    // читатели
    for (int i = 1; i <= num_readers; ++i) {
        threads.emplace_back(reader_thread, ref(*rw), i, read_iterations);
    }
    
    // писатели
    for (int i = 1; i <= num_writers; ++i) {
        threads.emplace_back(writer_thread, ref(*rw), i, write_iterations);
    }
    
    // завершение потоков
    for (auto& t : threads) {
        t.join();
    }
    
    // статистика
    print_stats(rw->stats);
}


void run() {
    cout << "\nВыберите алгоритм для задачи 'Читатели-писатели':\n";
    cout << "1 - Приоритет читателей (читатели никогда не ждут)\n";
    cout << "2 - Приоритет писателей (писатели имеют приоритет)\n";
    cout << "3 - Честное распределение\n";
    cout << "Ваш выбор (1-3): ";
    
    int choice;
    cin >> choice;
    
    AlgorithmType type;
    switch(choice) {
        case 1: type = AlgorithmType::READERS_PRIORITY; break;
        case 2: type = AlgorithmType::WRITERS_PRIORITY; break;
        case 3: type = AlgorithmType::FAIR_SOLUTION; break;
        default: 
            cout << "Неверный выбор. Используется приоритет читателей.\n";
            type = AlgorithmType::READERS_PRIORITY;
    }
    
    // параметры по умолчанию
    run(type, 4, 3, 5, 3);
}

} // namespace Task3