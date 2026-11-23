#pragma once
#include <fstream>
#include <string>
using namespace std;

class Statistics {
public:
    string* lines;
    int size;
    int capacity;

    int totalLines;
    int eventsApplied;
    int eventsIgnored;
    int rejectedChanges;
    int reroutes;
    int abandonedTrips;
    int chargingTrips;

    Statistics();
    ~Statistics();

    void resize();                                      
    void add(int time, string tag, string message);     
    void writeStep(ofstream &file);                     
};


