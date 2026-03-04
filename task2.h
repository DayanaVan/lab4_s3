#ifndef TASK2_H
#define TASK2_H

#include <vector>
#include <string>
#include <mutex>

using namespace std;

// Структура для результата сессии
struct SessionResult {
    int semester;           // Номер семестра
    string subject;         // Название дисциплины
    int grade;              // Отметка за экзамен (2-5)
    
    SessionResult(int sem = 0, const string& subj = "", int gr = 0) 
        : semester(sem), subject(subj), grade(gr) {}
};

// Структура для студента
struct Student {
    string fullName;        // ФИО
    string group;           // Номер группы
    vector<SessionResult> sessions; // Результаты сессий
    
    Student(const string& name = "", const string& grp = "") 
        : fullName(name), group(grp) {}
};

class Task2 {
public:
    // Запуск программы с вводом параметров
    static void run();
    
private:
    // Генерация случайных студентов
    static vector<Student> generateRandomStudents(int count);
    
    // Генерация случайных оценок
    static vector<SessionResult> generateRandomSessionResults();
    
    // Однопоточный расчет средней успеваемости
    static double calculateAverageGradeSingleThread(const vector<Student>& students,
                                                   const string& targetGroup,
                                                   int targetSemester,
                                                   int& studentsCount,
                                                   int& totalGrades);
    
    // Данные для потока
    struct ThreadData {
        const vector<Student>* students;
        const string* targetGroup;
        int targetSemester;
        int startIndex;
        int endIndex;
        double localSumGrades;
        int localGradesCount;
        int localStudentsCount;
    };
    
    // Функция потока для многопоточного расчета
    static void threadFunction(ThreadData* data,
                              double* globalSumGrades,
                              int* globalGradesCount,
                              int* globalStudentsCount,
                              mutex* resultMutex);
    
    // Многопоточный расчет средней успеваемости
    static double calculateAverageGradeMultiThread(const vector<Student>& students,
                                                  const string& targetGroup,
                                                  int targetSemester,
                                                  int& studentsCount,
                                                  int& totalGrades,
                                                  int numThreads);
    
    // Ввод параметров
    static void inputParameters(int& numStudents, int& numThreads, 
                                string& targetGroup, int& targetSemester);
    
    // Вывод результатов
    static void printResults(const vector<Student>& students,
                            const string& targetGroup,
                            int targetSemester,
                            int numThreads);
};

#endif 
