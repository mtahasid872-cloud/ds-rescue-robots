// Robot Manager
#include "robot.h"

RobotManager::RobotManager() {
    list = nullptr;
    count = 0;
}

RobotManager::~RobotManager() {
    for (int i = 0; i < count; i++) {
        delete[] list[i].route;
    }
    delete[] list;
}

int RobotManager::find(int id) {
    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            return i;
        }
    }
    return -1;
}

bool RobotManager::isFree(int r) {
    return list[r].state == "AVAILABLE" || list[r].state == "RECHARGING";
}

bool RobotManager::isMoving(int r) {
    return list[r].state == "TRAVELLING" || list[r].state == "RETURNING";
}

void RobotManager::clearRoute(int r) {
    delete[] list[r].route;
    list[r].route = nullptr;
    list[r].routeLength = 0;
    list[r].routePosition = 0;
    list[r].roadProgress = 0;
}
