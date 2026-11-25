
#include "simulation.h"
void Simulation::printSummary(ostream &out) {
    out << env.locationCount << " locations, " << env.roadCount << " connections ("
        << env.countBlocked() << " blocked), " << robots.count << " robots, "
        << requests.count << " requests, " << events.count << " events, max_steps " << maxSteps;
}

void Simulation::printLoadedData(ostream &out) {
    out << "PARAMETERS\n";
    out << "  max_steps " << maxSteps << ", speed " << speed
        << ", battery_per_cost_unit " << batteryPerCostUnit
        << ", battery_per_work_step " << batteryPerWorkStep
        << ", recharge_per_step " << rechargePerStep << "\n\n";

    out << "LOCATIONS (" << env.locationCount << ")\n";
    for (int i = 0; i < env.locationCount; i++) {
        out << "  " << env.locations[i].id << " " << env.locations[i].name << " " << env.locations[i].type << "\n";
    }

    out << "\nCONNECTIONS (" << env.roadCount << ")\n";
    for (int i = 0; i < env.roadCount; i++) {
        Road &road = env.roads[i];
        out << "  " << road.id << ": " << road.aId << " <-> " << road.bId << ", cost " << road.cost;
        if (road.blocked) {
            out << ", BLOCKED\n";
        }
        else {
            out << ", OPEN\n";
        }
    }

    out << "\nROBOTS (" << robots.count << ")\n";
    for (int i = 0; i < robots.count; i++) {
        Robot &rob = robots.list[i];
        out << "  " << rob.id << ": start " << rob.startId << ", " << rob.capability
            << ", battery " << rob.battery << "/" << rob.maxBattery << "\n";
    }

    out << "\nREQUESTS (" << requests.count << ")\n";
    for (int i = 0; i < requests.count; i++) {
        Request &req = requests.list[i];
        out << "  " << req.id << ": t=" << req.reportTime << ", location " << req.locationId << ", "
            << req.category << ", urgency " << req.urgency << ", duration " << req.duration << "\n";
    }

    out << "\nEVENTS (" << events.count << ", sorted by time; events at the same time keep their file order)\n";
    for (int i = 0; i < events.count; i++) {
        Event &e = events.list[i];
        out << "  t=" << e.time << " " << e.type << " " << e.id;
        if (e.type == "SET_URGENCY") {
            out << " " << e.newUrgency;
        }
        out << "\n";
    }
    out << "\n";
}

void Simulation::printStatistics(ostream &out) {
    int completed = 0;
    int failed = 0;
    int pending = 0;
    int assigned = 0;
    int inProgress = 0;
    int notReleased = 0;
    int reassignments = 0;
    int assignedCount = 0;
    long long waitSum = 0;         
    long long completionSum = 0;    

    for (int q = 0; q < requests.count; q++) {
        Request &req = requests.list[q];
        if (req.state == "COMPLETED") {
            completed++;
            completionSum += req.completeTime - req.reportTime;
        }
        else if (req.state == "FAILED") {
            failed++;
        }
        else if (req.state == "PENDING") {
            pending++;
        }
        else if (req.state == "ASSIGNED") {
            assigned++;
        }
        else if (req.state == "IN_PROGRESS") {
            inProgress++;
        }
        else {
            notReleased++;
        }

        reassignments += req.reassignments;
        if (req.assignTime != -1) {
            assignedCount++;
            waitSum += req.assignTime - req.reportTime;
        }
    }

    out << "\n========== FINAL STATISTICS ==========\n";
    out << "Scenario: " << name << "\n";
    out << "Steps simulated: " << maxSteps << " (the simulation ends when the step count reaches max_steps)\n";

    out << "\nREQUESTS\n";
    out << "  Total requests: " << requests.count << "\n";
    out << "  Completed: " << completed << "\n";
    out << "  Failed: " << failed << "\n";
    out << "  Unresolved at the end: " << (pending + assigned + inProgress)
        << " (PENDING " << pending << ", ASSIGNED " << assigned << ", IN_PROGRESS " << inProgress << ")\n";
    out << "  Never released (report_time >= max_steps): " << notReleased << "\n";
    out << "  Reassignments: " << reassignments << "\n";
    if (assignedCount > 0) {
        out << "  Average wait, report -> first assignment: " << (double)waitSum / assignedCount << " steps\n";
    }
    if (completed > 0) {
        out << "  Average time, report -> completed: " << (double)completionSum / completed << " steps\n";
    }

    long long totalDistance = 0;
    long long totalTravel = 0;
    long long totalWork = 0;
    long long totalRecharged = 0;
    int totalTasks = 0;

    out << "\nROBOTS\n";
    for (int r = 0; r < robots.count; r++) {
        Robot &rob = robots.list[r];
        out << "  Robot " << rob.id << " (" << rob.capability << "): " << rob.state
            << " at location " << env.locations[rob.location].id
            << ", battery " << rob.battery << "/" << rob.maxBattery
            << ", tasks completed " << rob.tasksCompleted
            << ", travel cost " << rob.distance
            << ", battery used for travel " << rob.batteryTravel
            << ", for work " << rob.batteryWork
            << ", recharged " << rob.batteryRecharged << "\n";

        totalDistance += rob.distance;
        totalTravel += rob.batteryTravel;
        totalWork += rob.batteryWork;
        totalRecharged += rob.batteryRecharged;
        totalTasks += rob.tasksCompleted;
    }

    out << "\nTOTALS\n";
    out << "  Tasks completed: " << totalTasks << "\n";
    out << "  Total travel cost: " << totalDistance << "\n";
    out << "  Battery used for travel: " << totalTravel << "\n";
    out << "  Battery used for work: " << totalWork << "\n";
    out << "  Battery used in total: " << (totalTravel + totalWork) << "\n";
    out << "  Battery recharged: " << totalRecharged << "\n";
    out << "  Trips to charging stations: " << stats.chargingTrips << "\n";
    out << "  Reroutes: " << stats.reroutes << "\n";
    out << "  Trips abandoned (no route or not enough battery): " << stats.abandonedTrips << "\n";

    int notApplied = 0;
    for (int i = 0; i < events.count; i++) {
        if (events.list[i].time >= maxSteps) {
            notApplied++;
        }
    }
    out << "\nEVENTS\n";
    out << "  Scheduled: " << events.count << "\n";
    out << "  Applied: " << stats.eventsApplied << "\n";
    out << "  Ignored (changed nothing): " << stats.eventsIgnored << "\n";
    out << "  Not applied (time >= max_steps): " << notApplied << "\n";
    out << "  Rejected state changes: " << stats.rejectedChanges << "\n";
    out << "  Lines in the simulation record: " << stats.totalLines << "\n";

    out << "\nFINAL REQUEST STATUSES\n";
    for (int q = 0; q < requests.count; q++) {
        Request &req = requests.list[q];
        out << "  Request " << req.id << " (" << req.category << ", urgency " << req.urgency
            << ", reported t=" << req.reportTime << ", location " << req.locationId << "): " << req.state;
        if (req.state == "COMPLETED") {
            out << " by robot " << req.completedBy << " at t=" << req.completeTime;
        }
        else if (req.robot != -1) {
            out << ", robot " << robots.list[req.robot].id;
        }
        if (req.reassignments > 0) {
            out << ", reassigned " << req.reassignments << " time(s)";
        }
        out << "\n";
    }
}
