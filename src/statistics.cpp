#include "statistics.h"
using namespace std;
Statistics::Statistics() {
    capacity = 8;
    size = 0;
    lines = new string[capacity];
    totalLines = 0;
    eventsApplied = 0;
    eventsIgnored = 0;
    rejectedChanges = 0;
    reroutes = 0;
    abandonedTrips = 0;
    chargingTrips = 0;
}

Statistics::~Statistics() {
    delete[] lines;
}

void Statistics::resize() {
    int newCapacity = capacity * 2;
    string* newLines = new string[newCapacity];
    for (int i = 0; i < size; i++) {
        newLines[i] = lines[i];
    }
    delete[] lines;
    lines = newLines;
    capacity = newCapacity;
}
void Statistics::add(int time, string tag, string message) {
    if (size == capacity) {
        resize();
    }
    lines[size] = "[t=" + to_string(time) + "] " + tag + ": " + message;
    size++;
    totalLines++;
}

void Statistics::writeStep(ofstream &file) {
    for (int i = 0; i < size; i++) {
        file << lines[i] << "\n";
    }
    size = 0;
}
