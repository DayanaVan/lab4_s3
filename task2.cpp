#include "task2.h"
#include <iostream>
#include <thread>
#include <mutex>
#include <cmath>
#include <chrono>
#include <limits>
#include <random>
#include <iomanip>

using namespace std;

double Task2::calculateDistance(const GeoPoint& p1, const GeoPoint& p2) {
    // преобразование градусов в радианы
    double lon1 = p1.longitude * M_PI / 180.0;
    double lat1 = p1.latitude * M_PI / 180.0;
    double lon2 = p2.longitude * M_PI / 180.0;
    double lat2 = p2.latitude * M_PI / 180.0;
    
    // разницы координат
    double dlon = lon2 - lon1;
    double dlat = lat2 - lat1;
    
    // расстояние между точками на сфере
    double a = sin(dlat/2) * sin(dlat/2) + cos(lat1) * cos(lat2) * sin(dlon/2) * sin(dlon/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    
    // радиус земли
    const double R = 6371.0;
    
    return R * c;
}

void Task2::findClosestPointSingleThread(const vector<GeoPoint>& points, 
                                         const GeoPoint& target,
                                         GeoPoint& closestPoint,
                                         double& minDistance,
                                         int& closestIndex) {
    minDistance = numeric_limits<double>::max(); // максимально возможное расстояние
    closestIndex = -1;
    
    for (size_t i = 0; i < points.size(); ++i) {
        double distance = calculateDistance(points[i], target); 
        if (distance < minDistance) { // точка ближе предыдущей
            minDistance = distance;
            closestPoint = points[i];
            closestIndex = i;
        }
    }
}

void Task2::threadFunction(ThreadData* data, 
                          double* globalMinDistance,
                          GeoPoint* globalClosestPoint,
                          int* globalClosestIndex,
                          mutex* resultMutex) {
    // локальные данные потока
    data->localMinDistance = numeric_limits<double>::max();
    data->localClosestIndex = -1;
    
    // поиск ближайшей точки 
    for (int i = data->startIndex; i < data->endIndex; ++i) {
        double distance = calculateDistance((*data->points)[i], *data->target);
        if (distance < data->localMinDistance) {
            data->localMinDistance = distance;
            data->localClosestPoint = (*data->points)[i];
            data->localClosestIndex = i;
        }
    }
    
    // обновление глобальных результатов
    lock_guard<mutex> lock(*resultMutex); // только один поток обновляет
    if (data->localMinDistance < *globalMinDistance) {
        *globalMinDistance = data->localMinDistance;
        *globalClosestPoint = data->localClosestPoint;
        *globalClosestIndex = data->localClosestIndex;
    }
}

void Task2::findClosestPointMultiThread(const vector<GeoPoint>& points,
                                        const GeoPoint& target,
                                        GeoPoint& closestPoint,
                                        double& minDistance,
                                        int& closestIndex,
                                        int numThreads) {
    minDistance = numeric_limits<double>::max();
    closestIndex = -1;
    
    // если потоков больше чем точек
    if (numThreads > static_cast<int>(points.size())) {
        numThreads = points.size();
    }
    
    vector<thread> threads; // потоки
    vector<ThreadData> threadData(numThreads); // данные
    mutex resultMutex;
    
    // размер блока данных для каждого потока
    int pointsPerThread = points.size() / numThreads;
    int remainder = points.size() % numThreads;
    
    // запуск потоков
    int startIndex = 0;
    for (int i = 0; i < numThreads; ++i) {
        int endIndex = startIndex + pointsPerThread + (i < remainder ? 1 : 0);
        
        threadData[i].points = &points;
        threadData[i].target = &target;
        threadData[i].startIndex = startIndex;
        threadData[i].endIndex = endIndex;
        
        threads.emplace_back(threadFunction, &threadData[i], 
                           &minDistance, &closestPoint, &closestIndex, &resultMutex);
        
        startIndex = endIndex;
    }
    
    // ожидание завершения
    for (auto& thread : threads) {
        thread.join();
    }
}

// случайные координаты
vector<GeoPoint> Task2::generateRandomPoints(int count) {
    vector<GeoPoint> points;
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<> lonDist(-180.0, 180.0);
    uniform_real_distribution<> latDist(-90.0, 90.0);
    
    for (int i = 0; i < count; ++i) {
        points.emplace_back(lonDist(gen), latDist(gen));
    }
    
    return points;
}

void Task2::run(int arraySize, int numThreads, double targetLon, double targetLat) {
    cout << "\nЗадание 2: Многопоточный поиск ближайшей географической точки \n";
    cout << "Размер массива: " << arraySize << " точек\n";
    cout << "Количество потоков: " << numThreads << "\n";
    cout << "Целевая точка T: долгота = " << targetLon 
         << ", широта = " << targetLat << "\n\n";
    
    // генерация случайных точек
    cout << "Генерация " << arraySize << " случайных точек...\n";
    vector<GeoPoint> points = generateRandomPoints(arraySize);
    GeoPoint targetPoint(targetLon, targetLat);
    
    // однопоточный поиск
    cout << "\n--- ОДНОПОТОЧНЫЙ ПОИСК ---\n";
    GeoPoint closestPointSingle;
    double minDistanceSingle;
    int closestIndexSingle;
    
    auto startSingle = chrono::high_resolution_clock::now();
    findClosestPointSingleThread(points, targetPoint, closestPointSingle, 
                                 minDistanceSingle, closestIndexSingle);
    auto endSingle = chrono::high_resolution_clock::now();
    auto durationSingle = chrono::duration_cast<chrono::milliseconds>(endSingle - startSingle);
    
    cout << "Время выполнения: " << durationSingle.count() << " мс\n";
    cout << "Ближайшая точка найдена на индексе: " << closestIndexSingle << "\n";
    cout << fixed << setprecision(6);
    cout << "Координаты ближайшей точки: долгота = " << closestPointSingle.longitude 
         << ", широта = " << closestPointSingle.latitude << "\n";
    cout << "Расстояние до точки T: " << minDistanceSingle << " км\n";
    
    // многопоточный поиск
    cout << "\n--- МНОГОПОТОЧНЫЙ ПОИСК (" << numThreads << " потока) ---\n";
    GeoPoint closestPointMulti;
    double minDistanceMulti;
    int closestIndexMulti;
    
    auto startMulti = chrono::high_resolution_clock::now();
    findClosestPointMultiThread(points, targetPoint, closestPointMulti, 
                                minDistanceMulti, closestIndexMulti, numThreads);
    auto endMulti = chrono::high_resolution_clock::now();
    auto durationMulti = chrono::duration_cast<chrono::milliseconds>(endMulti - startMulti);
    
    cout << "Время выполнения: " << durationMulti.count() << " мс\n";
    cout << "Ближайшая точка найдена на индексе: " << closestIndexMulti << "\n";
    cout << "Координаты ближайшей точки: долгота = " << closestPointMulti.longitude 
         << ", широта = " << closestPointMulti.latitude << "\n";
    cout << "Расстояние до точки T: " << minDistanceMulti << " км\n";
    
    // сравнение результатов
    cout << "\nСРАВНЕНИЕ РЕЗУЛЬТАТОВ\n";
    cout << fixed << setprecision(2);
    cout << "Ускорение: " << (double)durationSingle.count() / durationMulti.count() << "x\n";
    
    // проверка корректности
    if (closestIndexSingle == closestIndexMulti && 
        abs(minDistanceSingle - minDistanceMulti) < 0.0001) {
        cout << "Результаты однопоточного и многопоточного поиска совпадают!\n";
    } else {
        cout << "Результаты различаются!\n";
    }
    cout << resetiosflags(ios::fixed) << setprecision(6);
}