#include "task2.h"
#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <random>
#include <iomanip>
#include <limits>

using namespace std;

// Список возможных дисциплин
static const vector<string> SUBJECTS = {
    "Математика", "Физика", "Информатика", "Программирование",
    "Алгоритмы", "Базы данных", "Сети", "ООП",
    "История", "Философия", "Английский язык", "Экономика"
};

// Список возможных групп
static const vector<string> GROUPS = {
    "ГРП-21-1", "ГРП-21-2", "ГРП-22-1", "ГРП-22-2",
    "ИВТ-21-1", "ИВТ-21-2", "ПМИ-21-1", "ПМИ-21-2"
};

// Список возможных фамилий
static const vector<string> LAST_NAMES = {
    "Иванов", "Петров", "Сидоров", "Кузнецов", "Смирнов",
    "Попов", "Васильев", "Павлов", "Семенов", "Голубев",
    "Козлов", "Новиков", "Федоров", "Морозов", "Волков"
};

// Список возможных имен
static const vector<string> FIRST_NAMES = {
    "Александр", "Алексей", "Андрей", "Артем", "Борис",
    "Вадим", "Валентин", "Валерий", "Виктор", "Владимир",
    "Геннадий", "Георгий", "Денис", "Дмитрий", "Евгений"
};

// Список возможных отчеств
static const vector<string> MIDDLE_NAMES = {
    "Александрович", "Алексеевич", "Андреевич", "Артемович", "Борисович",
    "Вадимович", "Валентинович", "Валерьевич", "Викторович", "Владимирович"
};

vector<SessionResult> Task2::generateRandomSessionResults() {
    vector<SessionResult> results;
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> semDist(1, 8);  // 8 семестров
    uniform_int_distribution<> gradeDist(2, 5); // оценки 2-5
    
    // Генерируем от 5 до 15 дисциплин за все семестры
    int numSubjects = 5 + rand() % 11;
    
    for (int i = 0; i < numSubjects; ++i) {
        int semester = semDist(gen);
        string subject = SUBJECTS[rand() % SUBJECTS.size()];
        int grade = gradeDist(gen);
        results.emplace_back(semester, subject, grade);
    }
    
    return results;
}

vector<Student> Task2::generateRandomStudents(int count) {
    vector<Student> students;
    random_device rd;
    mt19937 gen(rd());
    
    cout << "\nГенерация " << count << " случайных студентов..." << endl;
    
    for (int i = 0; i < count; ++i) {
        // Генерация ФИО
        string lastName = LAST_NAMES[rand() % LAST_NAMES.size()];
        string firstName = FIRST_NAMES[rand() % FIRST_NAMES.size()];
        string middleName = MIDDLE_NAMES[rand() % MIDDLE_NAMES.size()];
        string fullName = lastName + " " + firstName + " " + middleName;
        
        // Выбор группы
        string group = GROUPS[rand() % GROUPS.size()];
        
        // Создание студента
        Student student(fullName, group);
        student.sessions = generateRandomSessionResults();
        
        students.push_back(student);
    }
    
    cout << "Генерация завершена!" << endl;
    return students;
}

double Task2::calculateAverageGradeSingleThread(const vector<Student>& students,
                                               const string& targetGroup,
                                               int targetSemester,
                                               int& studentsCount,
                                               int& totalGrades) {
    double sumGrades = 0.0;
    studentsCount = 0;
    totalGrades = 0;
    
    for (const auto& student : students) {
        if (student.group == targetGroup) {
            double studentSum = 0.0;
            int studentGradesCount = 0;
            
            for (const auto& session : student.sessions) {
                if (session.semester == targetSemester) {
                    studentSum += session.grade;
                    studentGradesCount++;
                }
            }
            
            if (studentGradesCount > 0) {
                sumGrades += studentSum;
                totalGrades += studentGradesCount;
                studentsCount++;
            }
        }
    }
    
    return (totalGrades > 0) ? (sumGrades / totalGrades) : 0.0;
}

void Task2::threadFunction(ThreadData* data,
                          double* globalSumGrades,
                          int* globalGradesCount,
                          int* globalStudentsCount,
                          mutex* resultMutex) {
    // Локальные переменные потока
    double localSum = 0.0;
    int localGrades = 0;
    int localStudents = 0;
    
    // Обработка своей части данных
    for (int i = data->startIndex; i < data->endIndex; ++i) {
        const Student& student = (*data->students)[i];
        
        if (student.group == *data->targetGroup) {
            double studentSum = 0.0;
            int studentGradesCount = 0;
            
            for (const auto& session : student.sessions) {
                if (session.semester == data->targetSemester) {
                    studentSum += session.grade;
                    studentGradesCount++;
                }
            }
            
            if (studentGradesCount > 0) {
                localSum += studentSum;
                localGrades += studentGradesCount;
                localStudents++;
            }
        }
    }
    
    // Обновление глобальных результатов
    lock_guard<mutex> lock(*resultMutex);
    *globalSumGrades += localSum;
    *globalGradesCount += localGrades;
    *globalStudentsCount += localStudents;
}

double Task2::calculateAverageGradeMultiThread(const vector<Student>& students,
                                              const string& targetGroup,
                                              int targetSemester,
                                              int& studentsCount,
                                              int& totalGrades,
                                              int numThreads) {
    double globalSumGrades = 0.0;
    studentsCount = 0;
    totalGrades = 0;
    
    // Если потоков больше чем студентов
    if (numThreads > static_cast<int>(students.size())) {
        numThreads = students.size();
    }
    
    vector<thread> threads;
    vector<ThreadData> threadData(numThreads);
    mutex resultMutex;
    
    // Распределение данных по потокам
    int studentsPerThread = students.size() / numThreads;
    int remainder = students.size() % numThreads;
    
    int startIndex = 0;
    for (int i = 0; i < numThreads; ++i) {
        int endIndex = startIndex + studentsPerThread + (i < remainder ? 1 : 0);
        
        threadData[i].students = &students;
        threadData[i].targetGroup = &targetGroup;
        threadData[i].targetSemester = targetSemester;
        threadData[i].startIndex = startIndex;
        threadData[i].endIndex = endIndex;
        
        threads.emplace_back(threadFunction, &threadData[i],
                           &globalSumGrades, &totalGrades, &studentsCount,
                           &resultMutex);
        
        startIndex = endIndex;
    }
    
    // Ожидание завершения потоков
    for (auto& thread : threads) {
        thread.join();
    }
    
    return (totalGrades > 0) ? (globalSumGrades / totalGrades) : 0.0;
}

void Task2::inputParameters(int& numStudents, int& numThreads, 
                           string& targetGroup, int& targetSemester) {
    // Ввод количества студентов
    while (true) {
        cout << "\nВведите количество студентов (от 1 до 100000): ";
        cin >> numStudents;
        
        if (cin.fail() || numStudents < 1 || numStudents > 100000) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите число от 1 до 100000.\n";
        } else {
            break;
        }
    }
    
    // Ввод количества потоков
    while (true) {
        cout << "Введите количество потоков (от 1 до 16): ";
        cin >> numThreads;
        
        if (cin.fail() || numThreads < 1 || numThreads > 16) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите число от 1 до 16.\n";
        } else {
            break;
        }
    }
    
    cin.ignore(); // Очистка буфера
    
    // Ввод группы
    cout << "Доступные группы: ";
    for (size_t i = 0; i < GROUPS.size(); ++i) {
        cout << GROUPS[i];
        if (i < GROUPS.size() - 1) cout << ", ";
    }
    cout << "\nВведите номер группы: ";
    getline(cin, targetGroup);
    
    // Ввод семестра
    while (true) {
        cout << "Введите номер семестра (от 1 до 8): ";
        cin >> targetSemester;
        
        if (cin.fail() || targetSemester < 1 || targetSemester > 8) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите число от 1 до 8.\n";
        } else {
            break;
        }
    }
}

void Task2::printResults(const vector<Student>& students,
                        const string& targetGroup,
                        int targetSemester,
                        int numThreads) {
    cout << "\n=== РЕЗУЛЬТАТЫ ===\n";
    cout << "Целевая группа: " << targetGroup << endl;
    cout << "Целевой семестр: " << targetSemester << endl;
    cout << "Общее количество студентов: " << students.size() << endl;
    
    // Однопоточный расчет
    cout << "\n--- ОДНОПОТОЧНЫЙ РАСЧЕТ ---\n";
    int singleStudentsCount, singleTotalGrades;
    
    auto startSingle = chrono::high_resolution_clock::now();
    double avgSingle = calculateAverageGradeSingleThread(students, targetGroup,
                                                        targetSemester,
                                                        singleStudentsCount,
                                                        singleTotalGrades);
    auto endSingle = chrono::high_resolution_clock::now();
    auto durationSingle = chrono::duration_cast<chrono::milliseconds>(endSingle - startSingle);
    
    cout << "Время выполнения: " << durationSingle.count() << " мс\n";
    cout << "Найдено студентов группы " << targetGroup << ": " << singleStudentsCount << endl;
    cout << "Общее количество оценок в семестре " << targetSemester << ": " << singleTotalGrades << endl;
    cout << fixed << setprecision(2);
    cout << "Средняя успеваемость: " << avgSingle << endl;
    
    // Многопоточный расчет
    cout << "\n--- МНОГОПОТОЧНЫЙ РАСЧЕТ (" << numThreads << " потока(ов)) ---\n";
    int multiStudentsCount, multiTotalGrades;
    
    auto startMulti = chrono::high_resolution_clock::now();
    double avgMulti = calculateAverageGradeMultiThread(students, targetGroup,
                                                      targetSemester,
                                                      multiStudentsCount,
                                                      multiTotalGrades,
                                                      numThreads);
    auto endMulti = chrono::high_resolution_clock::now();
    auto durationMulti = chrono::duration_cast<chrono::milliseconds>(endMulti - startMulti);
    
    cout << "Время выполнения: " << durationMulti.count() << " мс\n";
    cout << "Найдено студентов группы " << targetGroup << ": " << multiStudentsCount << endl;
    cout << "Общее количество оценок в семестре " << targetSemester << ": " << multiTotalGrades << endl;
    cout << "Средняя успеваемость: " << avgMulti << endl;
    
    // Сравнение результатов
    cout << "\n=== СРАВНЕНИЕ РЕЗУЛЬТАТОВ ===\n";
    cout << fixed << setprecision(2);
    cout << "Ускорение: " << (double)durationSingle.count() / durationMulti.count() << "x\n";
    
    // Проверка корректности
    if (abs(avgSingle - avgMulti) < 0.01 && 
        singleStudentsCount == multiStudentsCount &&
        singleTotalGrades == multiTotalGrades) {
        cout << "Результаты однопоточного и многопоточного расчета совпадают!\n";
    } else {
        cout << "Результаты различаются!\n";
        cout << "Разница в средней успеваемости: " << abs(avgSingle - avgMulti) << endl;
    }
    
    // Дополнительная информация
    if (singleStudentsCount == 0) {
        cout << "\nВнимание: студентов группы '" << targetGroup 
             << "' в семестре " << targetSemester << " не найдено!\n";
    } else {
        cout << "\nИнформация о результатах:\n";
        cout << "Количество студентов в группе: " << singleStudentsCount << endl;
        cout << "Количество оценок для расчета: " << singleTotalGrades << endl;
        cout << "Средний балл: " << avgSingle << endl;
    }
    
    cout << resetiosflags(ios::fixed) << setprecision(6);
}

void Task2::run() {
    // Ввод параметров
    int numStudents, numThreads, targetSemester;
    string targetGroup;
    
    inputParameters(numStudents, numThreads, targetGroup, targetSemester);
    
    // Генерация данных
    vector<Student> students = generateRandomStudents(numStudents);
    
    // Выполнение расчетов и вывод результатов
    printResults(students, targetGroup, targetSemester, numThreads);
}
