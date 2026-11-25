
#include "simulation.h"

void Simulation::applyEvents() {
    while (events.hasDue(now)) {
        applyEvent(events.list[events.next]);
        events.next++;
    }
}

void Simulation::applyEvent(Event &e) {
    if (e.type == "BLOCK" || e.type == "UNBLOCK") {
        eventRoad(e);
    }
    else if (e.type == "STATION_DOWN" || e.type == "STATION_UP") {
        eventStation(e);
    }
    else if (e.type == "SET_URGENCY") {
        eventUrgency(e);
    }
    else if (e.type == "ROBOT_OFFLINE") {
        eventRobotOffline(e);
    }
    else if (e.type == "ROBOT_ONLINE") {
        eventRobotOnline(e);
    }
}

// BLOCK / UNBLOCK: change the status of a road
void Simulation::eventRoad(Event &e) {
    Road &road = env.roads[e.target];
    bool block = (e.type == "BLOCK");
    string text = e.type + " connection " + to_string(road.id) + " (" + env.label(road.a) + " - " +
                  env.label(road.b) + ")";

    if (road.blocked == block) {
        if (block) {
            stats.add(now, "IGNORED", text + ": it is already BLOCKED");
        }
        else {
            stats.add(now, "IGNORED", text + ": it is already OPEN");
        }
        stats.eventsIgnored++;
        return;
    }

    road.blocked = block;
    stats.eventsApplied++;
    if (block) {
        stats.add(now, "EVENT", text + " is now BLOCKED");
        // a robot that is already on this road finishes crossing it
        for (int r = 0; r < robots.count; r++) {
            Robot &rob = robots.list[r];
            if (robots.isMoving(r) && rob.roadProgress > 0 && rob.route[rob.routePosition] == e.target) {
                stats.add(now, "INFO", "robot " + to_string(rob.id) + " is already on connection " +
                          to_string(road.id) + " and finishes crossing it");
            }
        }
    }
    else {
        stats.add(now, "EVENT", text + " is now OPEN");
    }
}

// change whether a charging station works
void Simulation::eventStation(Event &e) {
    Location &loc = env.locations[e.target];
    bool up = (e.type == "STATION_UP");
    string text = e.type + " " + env.label(e.target);

    if (loc.stationWorking == up) {
        if (up) {
            stats.add(now, "IGNORED", text + ": the station is already working");
        }
        else {
            stats.add(now, "IGNORED", text + ": the station is already down");
        }
        stats.eventsIgnored++;
        return;
    }

    loc.stationWorking = up;
    stats.eventsApplied++;
    if (up) {
        stats.add(now, "EVENT", text + ": the charging station is working again");
        return;
    }

    stats.add(now, "EVENT", text + ": the charging station is out of service");
    
    for (int r = 0; r < robots.count; r++) {
        Robot &rob = robots.list[r];
        if (rob.state == "RECHARGING" && rob.location == e.target) {
            setRobotState(r, "AVAILABLE");
            stats.add(now, "CHARGE_STOP", "robot " + to_string(rob.id) + " stops charging at " +
                      env.label(e.target) + " (station down), battery " + batteryText(r) + " -> AVAILABLE");
        }
    }
}

// change the urgency of a request.
void Simulation::eventUrgency(Event &e) {
    Request &req = requests.list[e.target];
    string text = "SET_URGENCY request " + to_string(req.id);

    if (req.state == "COMPLETED" || req.state == "FAILED") {
        stats.add(now, "IGNORED", text + " -> " + to_string(e.newUrgency) + ": the request is already " + req.state);
        stats.eventsIgnored++;
        return;
    }
    if (req.urgency == e.newUrgency) {
        stats.add(now, "IGNORED", text + ": urgency is already " + to_string(req.urgency));
        stats.eventsIgnored++;
        return;
    }

    int oldUrgency = req.urgency;
    req.urgency = e.newUrgency;
    if (req.state == "PENDING") {
        heap.rebuild();     // fix the heap order
    }
    stats.eventsApplied++;
    stats.add(now, "EVENT", text + " urgency " + to_string(oldUrgency) + " -> " + to_string(req.urgency) +
              " (request is " + req.state + ")");
}

// the robot stops everything.. If it was on a road it is put
// back at the location it left.. Its request returns to PENDING.
void Simulation::eventRobotOffline(Event &e) {
    int r = e.target;
    Robot &rob = robots.list[r];

    if (rob.state == "OFFLINE") {
        stats.add(now, "IGNORED", "ROBOT_OFFLINE robot " + to_string(rob.id) + ": it is already OFFLINE");
        stats.eventsIgnored++;
        return;
    }

    stats.eventsApplied++;
    stats.add(now, "EVENT", "ROBOT_OFFLINE robot " + to_string(rob.id) + " (was " + rob.state + " at " +
              env.label(rob.location) + ", battery " + batteryText(r) + ")");

    if (robots.isMoving(r) && rob.roadProgress > 0) {
        stats.add(now, "INFO", "robot " + to_string(rob.id) + " was on connection " +
                  to_string(env.roads[rob.route[rob.routePosition]].id) + "; placed back at " +
                  env.label(rob.location) + ", road progress cleared");
    }
    if (rob.request != -1) {
        returnRequest(r, "its robot went offline");
    }
    robots.clearRoute(r);
    rob.targetStation = -1;
    setRobotState(r, "OFFLINE");
}

// the robot is AVAILABLE again, same location, same battery.
void Simulation::eventRobotOnline(Event &e) {
    int r = e.target;
    Robot &rob = robots.list[r];

    if (rob.state != "OFFLINE") {
        stats.add(now, "IGNORED", "ROBOT_ONLINE robot " + to_string(rob.id) + ": it is not OFFLINE (state " +
                  rob.state + ")");
        stats.eventsIgnored++;
        return;
    }

    setRobotState(r, "AVAILABLE");
    stats.eventsApplied++;
    stats.add(now, "EVENT", "ROBOT_ONLINE robot " + to_string(rob.id) + " is AVAILABLE at " +
              env.label(rob.location) + " with battery " + batteryText(r));
}

