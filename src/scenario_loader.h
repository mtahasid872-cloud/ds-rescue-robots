#ifndef SCENARIO_LOADER_H
#define SCENARIO_LOADER_H

#include <string>
#include "simulation.h"
using namespace std;

class ScenarioLoader {
public:
    Simulation* sim;        // where the loaded data is stored
    int warnings;

    string section;
    int expected;
    int found;

    bool seenScenario;
    bool seenEnd;
    bool warnedAfterEnd;
    string paramNames[5];
    bool seenParam[5];
    string sectionNames[5];
    bool seenSection[5];

    ScenarioLoader();

    bool load(string fileName, Simulation &simulation);

    // messages
    bool error(int line, string message);       // prints and returns false
    bool errorNoLine(string message);           // prints and returns false
    void warning(int line, string message);
    bool readNumber(string word, string what, int line, int &value);

    // pass 1
    bool readLine(string line, int lineNumber);
    bool closeSection();
    bool readScenarioLine(string words[], int count, int line);
    bool readParamLine(string words[], int count, int line);
    bool readSectionHeader(string words[], int count, int line);
    bool readLocation(string words[], int count, int line);
    bool readRoad(string words[], int count, int line);
    bool readRobot(string words[], int count, int line);
    bool readRequest(string words[], int count, int line);
    bool readEvent(string words[], int count, int line);

    // pass 2
    bool checkEverything();
    bool checkLocations();
    bool checkRoads();
    bool checkRobots();
    bool checkRequests();
    bool checkEvents();
    void timeWarnings();
};

#endif
