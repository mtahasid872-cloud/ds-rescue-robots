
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

// BLOCK / UNBLOCK: change the status of a road.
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
