#ifndef TASK2_H
#define TASK2_H

#include <vector>
#include <mutex>

using namespace std;

// координаты
struct GeoPoint {
    double longitude; // долгота
    double latitude;  // широта
    
    GeoPoint(double lon = 0.0, double lat = 0.0) : longitude(lon), latitude(lat) {}
};

// поиск точки
class Task2 {
public:
    // запуск
    static void run(int arraySize = 1000, int numThreads = 4, 
                    double targetLon = 37.6173, double targetLat = 55.7558);
    
    static void test();
    
private:
    // расстояние
    static double calculateDistance(const GeoPoint& p1, const GeoPoint& p2);
    
    // однопоточный поискк
    static void findClosestPointSingleThread(const vector<GeoPoint>& points, 
                                            const GeoPoint& target,
                                            GeoPoint& closestPoint,
                                            double& minDistance,
                                            int& closestIndex);
    
    // передача данных
    struct ThreadData {
        const vector<GeoPoint>* points;
        const GeoPoint* target;
        int startIndex;
        int endIndex;
        double localMinDistance;
        GeoPoint localClosestPoint;
        int localClosestIndex;
    };
    
    // многопоточный поиск
    static void threadFunction(ThreadData* data, 
                              double* globalMinDistance,
                              GeoPoint* globalClosestPoint,
                              int* globalClosestIndex,
                              mutex* resultMutex);
    
    // поиск точки
    static void findClosestPointMultiThread(const vector<GeoPoint>& points,
                                           const GeoPoint& target,
                                           GeoPoint& closestPoint,
                                           double& minDistance,
                                           int& closestIndex,
                                           int numThreads);
    
    // генерация случайных точек
    static vector<GeoPoint> generateRandomPoints(int count);
};

#endif // TASK2_H