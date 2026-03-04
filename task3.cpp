#include "task3.h"

namespace Task3 {

// Конструктор вилки
Fork::Fork(int fork_id) : is_available(true), id(fork_id) {}

// Конструктор философа
Philosopher::Philosopher(int pid, Fork& left, Fork& right, mutex& cout_mutex_ref) 
    : id(pid), left_fork(left), right_fork(right), cout_mutex(cout_mutex_ref) {}

// Попытка взять вилку
bool Fork::pickUp(bool from_left, int philosopher_id, mutex& cout_mutex) {
    unique_lock<mutex> lock(mtx);
    
    if (from_left) {
        // Для левой вилки: ждём, пока она не станет доступной
        while (is_available == false) {
            cv.wait_for(lock, chrono::milliseconds(100));
        }
        is_available = false;
        return true;
    } else {
        // Для правой вилки: пробуем сразу, если занята — возвращаем false
        if (is_available) {
            is_available = false;
            return true;
        }
        return false;
    }
}

// Положить вилку обратно
void Fork::putDown(int philosopher_id, mutex& cout_mutex) {
    {
        lock_guard<mutex> lock(mtx);
        is_available = true;
    }
    cv.notify_one();  // Уведомляем одного ожидающего философа
}

// Процесс размышления
void Philosopher::think() {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(300, 800);
    
    {
        lock_guard<mutex> lock(cout_mutex);
        cout << "[Философ " << id << "] думает" << endl;
    }
    
    this_thread::sleep_for(chrono::milliseconds(dist(gen)));
}

// Процесс еды
void Philosopher::eat() {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(300, 600);
    
    {
        lock_guard<mutex> lock(cout_mutex);
        cout << "[Философ " << id << "] ест спагетти" << endl;
    }
    
    this_thread::sleep_for(chrono::milliseconds(dist(gen)));
    meals_eaten++;
    has_eaten = true;
}

// Основной цикл философа
void Philosopher::dine() {
    // Философ работает, пока не поест 1 раз
    while (running && meals_eaten < 1) {
        think();
        if (!running) break;
        
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[Философ " << id << "] захотел есть" << endl;
        }
        
        // Пытаемся взять левую вилку
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[Философ " << id << "] пытается взять левую вилку" << endl;
        }
        
        bool has_left = left_fork.pickUp(true, id, cout_mutex);
        if (!running) break;
        
        if (!has_left) {
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] не получил левую вилку, продолжает думать" << endl;
            }
            continue;
        }
        
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[Философ " << id << "] взял левую вилку" << endl;
        }
        
        // Пытаемся взять правую вилку
        {
            lock_guard<mutex> lock(cout_mutex);
            cout << "[Философ " << id << "] пытается взять правую вилку" << endl;
        }
        
        bool has_right = right_fork.pickUp(false, id, cout_mutex);
        if (!running) break;
        
        if (has_right) {
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] взял правую вилку" << endl;
            }
            
            eat();  // Едим
            if (!running) break;
            
            // Кладём правую вилку
            right_fork.putDown(id, cout_mutex);
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] положил правую вилку" << endl;
            }
            
            // Кладём левую вилку
            left_fork.putDown(id, cout_mutex);
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] положил левую вилку" << endl;
                cout << "[Философ " << id << "] поел" << endl;
            }
        } else {
            // Не удалось взять правую вилку — отпускаем левую
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] не получил правую вилку" << endl;
            }
            
            left_fork.putDown(id, cout_mutex);
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "[Философ " << id << "] отпустил левую вилку, будет думать дальше" << endl;
            }
        }
        
        if (!running) break;
        this_thread::sleep_for(chrono::milliseconds(50));  // Небольшая пауза перед следующей попыткой
    }
}

// Конструктор стола философов
DiningPhilosophers::DiningPhilosophers() {
    // Создаём вилки
    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        forks.push_back(make_unique<Fork>(i + 1));
    }
    
    // Создаём философов и раздаём им вилки
    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        philosophers.push_back(make_unique<Philosopher>(
            i + 1, 
            *forks[i],                           // Левая вилка
            *forks[(i + 1) % NUM_PHILOSOPHERS],  // Правая вилка (циклично)
            cout_mutex
        ));
    }
}

// Деструктор: останавливаем все потоки
DiningPhilosophers::~DiningPhilosophers() {
    stop();
}

// Проверка, все ли философы поели хотя бы 1 раз
bool DiningPhilosophers::allHaveEaten() {
    for (const auto& philosopher : philosophers) {
        if (philosopher && philosopher->getMeals() < 1) {
            return false;
        }
    }
    return true;
}

// Поток проверки завершения
void DiningPhilosophers::check_completion_thread() {
    while (running) {
        this_thread::sleep_for(chrono::milliseconds(100));
        
        if (allHaveEaten()) {
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << "\nВсе философы поели." << endl;
            }
            stop();
            break;
        }
    }
}

// Запуск ужина
void DiningPhilosophers::start() {
    if (running) return;
    
    running = true;
    
    // Запускаем поток проверки завершения
    thread completion_checker([this]() {
        check_completion_thread();
    });
    
    // Запускаем потоки философов
    for (size_t i = 0; i < philosophers.size(); ++i) {
        threads.emplace_back([this, i]() {
            philosophers[i]->dine();
        });
    }
    
    // Ожидаем завершения всех философов
    for (auto& thread : threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    threads.clear();
    
    // Ожидаем завершения проверки
    if (completion_checker.joinable()) {
        completion_checker.join();
    }
}

// Остановка ужина
void DiningPhilosophers::stop() {
    if (!running) return;
    
    running = false;
    
    // Останавливаем философов
    for (auto& philosopher : philosophers) {
        if (philosopher) {
            philosopher->stop();
        }
    }
    
    // Ожидаем завершения потоков
    for (auto& thread : threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    threads.clear();
}

// Статический метод для запуска 6
void DiningPhilosophers::run() {
    cout << "\n5 философов, 5 вилок" << endl;
    
    cout << "Нажмите Enter для запуска..." << endl;
    cin.ignore();
    cin.get();
    
    DiningPhilosophers dp;
    dp.start();
}

}
