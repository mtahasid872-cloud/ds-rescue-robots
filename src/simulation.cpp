#include "simulation.h"

Simulation::Simulation() {
    name = "";
    maxSteps = 0;
    speed = 1;
    batteryPerCostUnit = 0;
    batteryPerWorkStep = 0;
    rechargePerStep = 0;
    now = 0;
    batteryGained = false;
}

void Simulation::run(ofstream &record) {
    heap.setup(requests.list, requests.count);
    record << "========== SIMULATION RECORD ==========\n";

    for (now = 0; now < maxSteps; now++) {
        applyEvents();         
        releaseRequests();      
        updateRobots();         
        if (now == 0 || stats.size > 0 || batteryGained) {
            assignRequests();   
            checkBatteries();   
        }
        batteryGained = false;

        stats.writeStep(record);    
    }

    record << "[end] simulation stopped: the step count reached max_steps = " << maxSteps << "\n";
}

void Simulation::setRobotState(int r, string newState) {
    Robot &rob = robots.list[r];
    if (!robotChangeAllowed(rob.state, newState)) {
        stats.add(now, "REJECTED", "robot " + to_string(rob.id) + " cannot change from " +
                  rob.state + " to " + newState);
        stats.rejectedChanges++;
        return;
    }
    if (rob.state == "AVAILABLE") {
        rob.noStationLogged = false;
    }
    rob.state = newState;
}

void Simulation::setRequestState(int q, string newState) {
    Request &req = requests.list[q];
    if (!requestChangeAllowed(req.state, newState)) {
        stats.add(now, "REJECTED", "request " + to_string(req.id) + " cannot change from " +
                  req.state + " to " + newState);
        stats.rejectedChanges++;
        return;
    }
    req.state = newState;
}

void Simulation::returnRequest(int r, string reason) {
    Robot &rob = robots.list[r];
    if (rob.request == -1) {
        return;
    }
    int q = rob.request;
    Request &req = requests.list[q];

    setRequestState(q, "PENDING");
    req.robot = -1;
    req.workDone = 0;
    req.reassignments++;
    heap.insert(q);
    rob.request = -1;

    stats.add(now, "TASK_RETURN", "request " + to_string(req.id) + " returns to PENDING (reassignment " +
              to_string(req.reassignments) + "): " + reason);
}

string Simulation::routeText(int r) {
    Robot &rob = robots.list[r];
    int place = rob.location;
    string text = to_string(env.locations[place].id);

    for (int i = rob.routePosition; i < rob.routeLength; i++) {
        place = env.otherEnd(rob.route[i], place);
        text += "-" + to_string(env.locations[place].id);
    }
    return text;
}

string Simulation::batteryText(int r) {
    return to_string(robots.list[r].battery) + "/" + to_string(robots.list[r].maxBattery);
}

void Simulation::releaseRequests() {
    for (int q = 0; q < requests.count; q++) {
        Request &req = requests.list[q];
        if (req.state != "NOT_REPORTED" || req.reportTime != now) {
            continue;
        }

        string reason = whyNeverServed(q);
        if (reason != "") {
            setRequestState(q, "FAILED");
            stats.add(now, "FAILED", "request " + to_string(req.id) + " (" + req.category + ") at " +
                      env.label(req.location) + " can never be served: " + reason);
        }
        else {
            setRequestState(q, "PENDING");
            heap.insert(q);
            stats.add(now, "REPORTED", "request " + to_string(req.id) + " (" + req.category + ", urgency " +
                      to_string(req.urgency) + ", " + to_string(req.duration) + " work steps) at " +
                      env.label(req.location) + " -> PENDING");
        }
    }
}

string Simulation::whyNeverServed(int q) {
    Request &req = requests.list[q];
    bool anyCapable = false;
    long long biggestBattery = 0;

    for (int r = 0; r < robots.count; r++) {
        if (canServe(robots.list[r].capability, req.category)) {
            anyCapable = true;
            if (robots.list[r].maxBattery > biggestBattery) {
                biggestBattery = robots.list[r].maxBattery;
            }
        }
    }

    if (!anyCapable) {
        return "no robot has capability " + req.category + " or GENERAL";
    }
    long long workBattery = (long long)req.duration * batteryPerWorkStep;
    if (workBattery > biggestBattery) {
        return "work needs " + to_string(workBattery) + " battery but the largest capable robot has max_battery " +
               to_string(biggestBattery);
    }
    return "";
}
void Simulation::updateRobots() {
    for (int r = 0; r < robots.count; r++) {
        string state = robots.list[r].state;
        if (state == "TRAVELLING" || state == "RETURNING") {
            moveRobot(r);
        }
        else if (state == "PERFORMING") {
            workRobot(r);
        }
        else if (state == "RECHARGING") {
            chargeRobot(r);
        }
    }
}

void Simulation::moveRobot(int r) {
    Robot &rob = robots.list[r];

    if (rob.roadProgress == 0) {
        if (rob.state == "RETURNING" && rob.targetStation != -1 &&
            !env.locations[rob.targetStation].stationWorking) {
            goToStation(r, "its station went down");
            if (rob.state != "RETURNING") {
                return;
            }
        }
        if (rob.routePosition >= rob.routeLength) {
            arrive(r);
            return;
        }
        if (env.roads[rob.route[rob.routePosition]].blocked) {
            if (!handleBlockedRoad(r)) {
                return;     
            }
        }

        int nextRoad = rob.route[rob.routePosition];
        stats.add(now, "ENTER", "robot " + to_string(rob.id) + " (" + rob.state + ") enters connection " +
                  to_string(env.roads[nextRoad].id) + ": " + env.label(rob.location) + " -> " +
                  env.label(env.otherEnd(nextRoad, rob.location)) + ", cost " + to_string(env.roads[nextRoad].cost));
    }

    int road = rob.route[rob.routePosition];
    int remaining = env.roads[road].cost - rob.roadProgress;
    int moved = speed;
    if (moved > remaining) {
        moved = remaining;
    }
    long long used = (long long)moved * batteryPerCostUnit;
    if (used > rob.battery) {
        used = rob.battery;    
    }
    rob.roadProgress += moved;
    rob.distance += moved;
    rob.battery -= used;
    rob.batteryTravel += used;

    if (rob.roadProgress >= env.roads[road].cost) {
        rob.location = env.otherEnd(road, rob.location);
        rob.routePosition++;
        rob.roadProgress = 0;

        if (rob.routePosition >= rob.routeLength) {
            arrive(r);
        }
        else if (rob.state == "RETURNING" && rob.targetStation != -1 &&
                 !env.locations[rob.targetStation].stationWorking) {
            goToStation(r, "its station went down");
        }
    }
}
bool Simulation::handleBlockedRoad(int r) {
    Robot &rob = robots.list[r];
    string blockedId = to_string(env.roads[rob.route[rob.routePosition]].id);
    string start = "robot " + to_string(rob.id) + " at " + env.label(rob.location) + ": connection " + blockedId;

    if (rob.state == "RETURNING") {
        stats.add(now, "INFO", start + " on the way to its station is blocked");
        goToStation(r, "its road was blocked");
        if (rob.state == "RETURNING") {
            stats.reroutes++;
            return true;
        }
        return false;
    }

    Request &req = requests.list[rob.request];
    env.dijkstra(rob.location, req.location);

    if (env.dist[req.location] != -1) {
        long long cost = env.dist[req.location];
        long long need = cost * batteryPerCostUnit + (long long)req.duration * batteryPerWorkStep;

        if (rob.battery >= need) {
            robots.clearRoute(r);
            rob.route = env.routeFromSource(req.location, rob.routeLength);
            stats.reroutes++;
            stats.add(now, "REROUTE", start + " is blocked; new route to request " + to_string(req.id) +
                      " cost " + to_string(cost) + " (battery " + to_string(rob.battery) + ", needs " +
                      to_string(need) + "): " + routeText(r));
            return true;
        }
        stats.add(now, "ABORT", start + " is blocked; the new route (cost " + to_string(cost) + ") needs " +
                  to_string(need) + " battery but the robot has " + to_string(rob.battery));
    }
    else {
        stats.add(now, "ABORT", start + " is blocked and there is no open route to " + env.label(req.location));
    }

    stats.abandonedTrips++;
    robots.clearRoute(r);
    returnRequest(r, "the robot could not continue to the request");
    setRobotState(r, "AVAILABLE");
    return false;
}

void Simulation::arrive(int r) {
    Robot &rob = robots.list[r];
    robots.clearRoute(r);

    if (rob.state == "TRAVELLING") {
        Request &req = requests.list[rob.request];
        setRobotState(r, "PERFORMING");
        setRequestState(rob.request, "IN_PROGRESS");
        req.workDone = 0;
        stats.add(now, "ARRIVE", "robot " + to_string(rob.id) + " arrived at " + env.label(rob.location) +
                  "; request " + to_string(req.id) + " IN_PROGRESS (" + to_string(req.duration) + " work steps)");
    }
    else if (rob.state == "RETURNING") {
        if (rob.location == rob.targetStation && env.locations[rob.location].stationWorking) {
            setRobotState(r, "RECHARGING");
            stats.add(now, "CHARGE_START", "robot " + to_string(rob.id) + " reached station " +
                      env.label(rob.location) + " -> RECHARGING (battery " + batteryText(r) + ")");
        }
        else {
            goToStation(r, "the station it reached is down");
        }
    }
}

void Simulation::workRobot(int r) {
    Robot &rob = robots.list[r];
    int q = rob.request;
    Request &req = requests.list[q];

    long long used = batteryPerWorkStep;
    if (used > rob.battery) {
        used = rob.battery;     
    }
    rob.battery -= used;
    rob.batteryWork += used;
    req.workDone++;

    if (req.workDone >= req.duration) {
        setRequestState(q, "COMPLETED");
        req.completeTime = now;
        req.completedBy = rob.id;
        req.robot = -1;
        rob.request = -1;
        rob.tasksCompleted++;
        setRobotState(r, "AVAILABLE");      
        stats.add(now, "COMPLETE", "request " + to_string(req.id) + " completed by robot " + to_string(rob.id) +
                  " at " + env.label(rob.location) + " (battery " + batteryText(r) + ") -> robot AVAILABLE");
    }
}

void Simulation::chargeRobot(int r) {
    Robot &rob = robots.list[r];

    long long gain = rechargePerStep;
    if (gain > rob.maxBattery - rob.battery) {
        gain = rob.maxBattery - rob.battery;   
    }
    rob.battery += gain;
    rob.batteryRecharged += gain;
    if (gain > 0) {
        batteryGained = true;
    }

    if (rob.battery >= rob.maxBattery) {
        setRobotState(r, "AVAILABLE");
        stats.add(now, "CHARGE_FULL", "robot " + to_string(rob.id) + " fully charged at " +
                  env.label(rob.location) + " (" + batteryText(r) + ") -> AVAILABLE");
    }
}


void Simulation::assignRequests() {
    if (heap.isEmpty()) {
        return;
    }
    int freeRobots = 0;
    for (int r = 0; r < robots.count; r++) {
        if (robots.isFree(r)) {
            freeRobots++;
        }
    }
    if (freeRobots == 0) {
        return;
    }

    int* waiting = new int[heap.size];
    int waitingCount = 0;

    while (!heap.isEmpty() && freeRobots > 0) {
        int q = heap.removeTop();       
        int r = chooseRobot(q);
        if (r != -1) {
            assign(q, r);
            freeRobots--;
        }
        else {
            waiting[waitingCount] = q;
            waitingCount++;
        }
    }

    for (int i = 0; i < waitingCount; i++) {
        heap.insert(waiting[i]);        
    }
    delete[] waiting;
}

int Simulation::chooseRobot(int q) {
    Request &req = requests.list[q];

    env.dijkstra(req.location, -1);

    int best = -1;
    bool bestSpecialist = false;
    long long bestCost = 0;

    for (int r = 0; r < robots.count; r++) {
        Robot &rob = robots.list[r];
        if (!robots.isFree(r) || !canServe(rob.capability, req.category)) {
            continue;
        }
        if (env.dist[rob.location] == -1) {
            continue;     
        }
        long long cost = env.dist[rob.location];
        long long need = cost * batteryPerCostUnit + (long long)req.duration * batteryPerWorkStep;
        if (rob.battery < need) {
            continue;       
        }

        bool specialist = (rob.capability == req.category);
        bool better = false;
        if (best == -1) {
            better = true;
        }
        else if (specialist != bestSpecialist) {
            better = specialist;
        }
        else if (cost < bestCost) {
            better = true;
        }
        else if (cost == bestCost && rob.id < robots.list[best].id) {
            better = true;
        }

        if (better) {
            best = r;
            bestSpecialist = specialist;
            bestCost = cost;
        }
    }
    return best;
}

void Simulation::assign(int q, int r) {
    Robot &rob = robots.list[r];
    Request &req = requests.list[q];
    long long cost = env.dist[rob.location];
    long long need = cost * batteryPerCostUnit + (long long)req.duration * batteryPerWorkStep;

    if (rob.state == "RECHARGING") {
        stats.add(now, "CHARGE_STOP", "robot " + to_string(rob.id) + " stops charging at " + env.label(rob.location) +
                  " to take request " + to_string(req.id) + " (battery kept: " + batteryText(r) + ")");
    }

    robots.clearRoute(r);
    rob.route = env.routeToSource(rob.location, rob.routeLength);
    rob.request = q;
    rob.targetStation = -1;

    setRequestState(q, "ASSIGNED");
    req.robot = r;
    if (req.assignTime == -1) {
        req.assignTime = now;
    }

    string kind = rob.capability;
    if (rob.capability == req.category) {
        kind += ", specialist";
    }
    stats.add(now, "ASSIGN", "request " + to_string(req.id) + " (" + req.category + ", urgency " +
              to_string(req.urgency) + ") -> robot " + to_string(rob.id) + " (" + kind + ") at " +
              env.label(rob.location) + ": route cost " + to_string(cost) + " to " + env.label(req.location) +
              ", battery needed " + to_string(need) + " of " + to_string(rob.battery));

    if (rob.routeLength == 0) {
        robots.clearRoute(r);
        setRobotState(r, "PERFORMING");
        setRequestState(q, "IN_PROGRESS");
        req.workDone = 0;
        stats.add(now, "ARRIVE", "robot " + to_string(rob.id) + " is already at " + env.label(req.location) +
                  "; request " + to_string(req.id) + " IN_PROGRESS (" + to_string(req.duration) + " work steps)");
    }
    else {
        setRobotState(r, "TRAVELLING");
        stats.add(now, "ROUTE", "robot " + to_string(rob.id) + " route: " + routeText(r));
    }
}


void Simulation::checkBatteries() {
    for (int r = 0; r < robots.count; r++) {
        Robot &rob = robots.list[r];
        if (rob.state == "AVAILABLE" && rob.battery * 2 < rob.maxBattery) {
            goToStation(r, "battery below 50%");
        }
    }
}

void Simulation::goToStation(int r, string reason) {
    Robot &rob = robots.list[r];
    string who = "robot " + to_string(rob.id) + " (" + reason + ", battery " + batteryText(r) + ")";

    env.dijkstra(rob.location, -1);

    int best = -1;
    for (int i = 0; i < env.locationCount; i++) {
        Location &loc = env.locations[i];
        if (loc.type != "CHARGING" || !loc.stationWorking || env.dist[i] == -1) {
            continue;
        }
        if (env.dist[i] * batteryPerCostUnit > rob.battery) {
            continue;       
        }
        if (best == -1 || env.dist[i] < env.dist[best] ||
            (env.dist[i] == env.dist[best] && loc.id < env.locations[best].id)) {
            best = i;
        }
    }

    robots.clearRoute(r);

    if (best == -1) {
        rob.targetStation = -1;
        if (rob.state != "AVAILABLE") {
            setRobotState(r, "AVAILABLE");
        }
        if (!rob.noStationLogged) {
            stats.add(now, "NO_STATION", who + " at " + env.label(rob.location) +
                      " cannot reach any working charging station; stays AVAILABLE and retries every step");
            rob.noStationLogged = true;
        }
        return;
    }

    rob.targetStation = best;

    if (best == rob.location) {
        setRobotState(r, "RECHARGING");
        stats.add(now, "CHARGE_START", who + " is at station " + env.label(best) + " -> RECHARGING");
        return;
    }

    long long cost = env.dist[best];
    rob.route = env.routeFromSource(best, rob.routeLength);
    if (rob.state != "RETURNING") {
        setRobotState(r, "RETURNING");
        stats.chargingTrips++;
    }
    stats.add(now, "CHARGE_GO", who + " RETURNING to station " + env.label(best) + ", route cost " +
              to_string(cost) + ": " + routeText(r));
}
