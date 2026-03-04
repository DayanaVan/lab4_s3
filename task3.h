#ifndef TASK3_H
#define TASK3_H

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <atomic>
#include <random>
#include <chrono>

using namespace std;

namespace Task3 {

// Класс вилки, которую могут использовать философы
class Fork {
private:
    mutex mtx;                    
    condition_variable cv;        
    bool is_available;            
    int id;                       
    
public:
    Fork(int fork_id);
    
    // Запрещаем копирование и перемещение
    Fork(const Fork&) = delete;
    Fork& operator=(const Fork&) = delete;
    Fork(Fork&&) = delete;
    Fork& operator=(Fork&&) = delete;
    
    // Попытка взять вилку: from_left = true, если вилка левая
    bool pickUp(bool from_left, int philosopher_id, mutex& cout_mutex);
    
    // Положить вилку обратно
    void putDown(int philosopher_id, mutex& cout_mutex);
    
    int getId() const { return id; }
};

// Класс философа
class Philosopher {
private:
    int id;                       
    Fork& left_fork;              
    Fork& right_fork;            
    mutex& cout_mutex;            
    atomic<int> meals_eaten{0};   
    atomic<bool> has_eaten{false};
    atomic<bool> running{true};   
    
    void think();  
    void eat();  
    
public:
    Philosopher(int id, Fork& left, Fork& right, mutex& cout_mutex);
    
    // Запрещаем копирование
    Philosopher(const Philosopher&) = delete;
    Philosopher& operator=(const Philosopher&) = delete;
    
    void dine();            // Основной цикл жизни философа
    void stop() { running = false; } // Остановка философа
    
    // Геттеры
    int getId() const { return id; }
    int getMeals() const { return meals_eaten; }
    bool getHasEaten() const { return has_eaten; }
};

// Класс, управляющий ужином философов
class DiningPhilosophers {
private:
    static const int NUM_PHILOSOPHERS = 5;  
    
    vector<unique_ptr<Fork>> forks;         // Коллекция вилок
    vector<unique_ptr<Philosopher>> philosophers; // Коллекция философов
    vector<thread> threads;                 // Потоки философов
    
    atomic<bool> running{false};            // Флаг работы всей системы
    mutex cout_mutex;                       
    
    bool allHaveEaten();                    
    void check_completion_thread();                            
    
public:
    DiningPhilosophers();
    ~DiningPhilosophers();
    
    void start();  
    void stop();   
    
    static void run();  
};

} 

#endif
