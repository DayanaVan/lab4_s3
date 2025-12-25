#include "task1.h"
#include "task2.h"
#include "task3.h"
#include <iostream>
#include <locale>

void runMenu() {
    setlocale(LC_ALL, "Russian");
    
    int choice;
    
    do {
        std::cout << "\nЛабораторная работа 4: многопоточность\n";
        std::cout << "1. Задача 1 - Примитивы синхронизации\n";
        std::cout << "2. Задача 2 - Параллельная обработка\n";
        std::cout << "3. Задача 3 - Читатели-писатели\n";
        std::cout << "0. Выход\n";
        std::cout << "Выберите задачу: ";
        std::cin >> choice;
        
        switch(choice) {
            case 1:
                std::cout << "\nЗапуск задачи 1...\n";
                Task1::RunAllTests(4, 10000);
                break;
            case 2:
                std::cout << "\nЗапуск задачи 2...\n";
                Task2::run();
                break;
            case 3:
                std::cout << "\nЗапуск задачи 3...\n";
                Task3::run();
                break;
            case 0:
                std::cout << "Выход...\n";
                break;
            default:
                std::cout << "Неверный выбор!\n";
        }
        
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        
    } while (choice != 0);
}

int main() {
    runMenu();
    return 0;
}