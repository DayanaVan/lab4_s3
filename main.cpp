#include "task1.h"
#include "task2.h"
#include "task3.h"
#include <iostream>
#include <locale>

using namespace std;

void runMenu() {
    setlocale(LC_ALL, "Russian");
    
    int choice;
    
    do {
        cout << "\n1. Примитивы синхронизации\n";
        cout << "2. Параллельная обработка\n";
        cout << "3. Обедающие философы\n";
        cout << "0. Выход\n";
        cout << "Выберите задачу: ";
        cin >> choice;
        
        switch(choice) {
            case 1:
                cout << "\nЗапуск задачи 1...\n";
                Task1::RunAllTests(4, 10000);
                break;
            case 2:
                cout << "\nЗапуск задачи 2...\n";
                Task2::run();
                break;
            case 3:
                cout << "\nЗапуск задачи 3...\n";
                Task3::DiningPhilosophers::run();
                break;
            case 0:
                cout << "Выход...\n";
                break;
            default:
                cout << "Неверный выбор!\n";
        }
        
        cin.clear();
        cin.ignore(10000, '\n');
        
    } while (choice != 0);
}

int main() {
    runMenu();
    return 0;
}
