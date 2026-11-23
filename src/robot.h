// Robot Manager
// using dynamically allocated arrays
#ifndef ROBOT_H
#define ROBOT_H

#include <string>
using namespace std;

struct Robot {
    
    int id;
    int startId;            // start location ID written in the file
    string capability;      // MEDICAL, FIRE, SUPPLY, SEARCH or GENERAL
    long long maxBattery;
    int line;

    
    int location;           // position in the locations array

    long long battery;
    string state;           // AVAILABLE, TRAVELLING, RETURNING, RECHARGING, OFFLINE

    int request;            // position of its request
    int* route;            
    int routeLength;
    int routePosition;      // which road of the route comes next
    int roadProgress;       // cost units already driven on that road
    int targetStation;      // station it is returning to
    bool noStationLogged;   

    int tasksCompleted;
    long long distance;         // total road cost travelled
    long long batteryTravel;    // battery used for travelling
    long long batteryWork;      // battery used for working
    long long batteryRecharged;

    Robot() {
        id = 0;
        startId = 0;
        capability = "";
        maxBattery = 0;
        line = 0;
        location = -1;
        battery = 0;
        state = "available";
        request = -1;
        route = nullptr;
        routeLength = 0;
        routePosition = 0;
        roadProgress = 0;
        targetStation = -1;
        noStationLogged = false;
        tasksCompleted = 0;
        distance = 0;
        batteryTravel = 0;
        batteryWork = 0;
        batteryRecharged = 0;
    }

};

class RobotManager {
public:
    Robot* list;
    int count;

    RobotManager();
    ~RobotManager();
    int find(int id);
    bool isFree(int r);
    bool isMoving(int r);
    void clearRoute(int r);
};

#endif
