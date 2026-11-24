#pragma once
#include <fstream>
#include <iostream>
#include <string>
#include "environment.h"
#include "event_manager.h"
#include "helpers.h"
#include "rescue_request.h"
#include "robot.h"
#include "statistics.h"
using namespace std;

class Simulation {
public:
    string name;
    int maxSteps;
    int speed;
    int batteryPerCostUnit;
    int batteryPerWorkStep;
    int rechargePerStep;

    Environment env;
    RobotManager robots;
    RequestManager requests;
    RequestHeap heap;          
    EventManager events;
    Statistics stats;

    int now;                   
    bool batteryGained;         

    Simulation();

    void run(ofstream &record);

    void applyEvents();
    void applyEvent(Event &e);
    void eventRoad(Event &e);
    void eventStation(Event &e);
    void eventUrgency(Event &e);
    void eventRobotOffline(Event &e);
    void eventRobotOnline(Event &e);
    void releaseRequests();
    string whyNeverServed(int q);      
    void updateRobots();
    void moveRobot(int r);
    bool handleBlockedRoad(int r);
    void arrive(int r);
    void workRobot(int r);
    void chargeRobot(int r);
    void assignRequests();
    int chooseRobot(int q);
    void assign(int q, int r);
    void checkBatteries();
    void goToStation(int r, string reason);
    void setRobotState(int r, string newState);
    void setRequestState(int q, string newState);
    void returnRequest(int r, string reason);   
    string routeText(int r);                   
    string batteryText(int r);                 

    void printSummary(ostream &out);
    void printLoadedData(ostream &out);
    void printStatistics(ostream &out);
};

