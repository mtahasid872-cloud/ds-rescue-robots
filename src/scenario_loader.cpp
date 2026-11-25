// scenario Loader and Validator
#include <fstream>
#include <iostream>
#include "scenario_loader.h"

ScenarioLoader::ScenarioLoader() {
    sim = nullptr;
    warnings = 0;
    section = "";
    expected = 0;
    found = 0;
    seenScenario = false;
    seenEnd = false;
    warnedAfterEnd = false;

    paramNames[0] = "max_steps";
    paramNames[1] = "speed";
    paramNames[2] = "battery_per_cost_unit";
    paramNames[3] = "battery_per_work_step";
    paramNames[4] = "recharge_per_step";

    sectionNames[0] = "LOCATIONS";
    sectionNames[1] = "CONNECTIONS";
    sectionNames[2] = "ROBOTS";
    sectionNames[3] = "REQUESTS";
    sectionNames[4] = "EVENTS";

    for (int i = 0; i < 5; i++) {
        seenParam[i] = false;
        seenSection[i] = false;
    }
}

// messages

string cleanText(string text) {
    int length = text.length();
    for (int i = 0; i < length; i++) {
        if (text[i] < 32 || text[i] > 126) {
            text[i] = '?';
        }
    }
    return text;
}

bool ScenarioLoader::error(int line, string message) {
    cout << "Error (line " << line << "): " << cleanText(message) << endl;
    return false;
}

bool ScenarioLoader::errorNoLine(string message) {
    cout << "Error: " << cleanText(message) << endl;
    return false;
}

void ScenarioLoader::warning(int line, string message) {
    cout << "Warning (line " << line << "): " << cleanText(message) << endl;
    warnings++;
}

bool ScenarioLoader::readNumber(string word, string what, int line, int &value) {
    if (!toNumber(word, value)) {
        return error(line, what + " '" + word + "' is not a valid integer (allowed: -1000000 to 1000000)");
    }
    return true;
}

// loading

bool ScenarioLoader::load(string fileName, Simulation &simulation) {
    sim = &simulation;

    ifstream file(fileName);
    if (!file.is_open()) {
        return errorNoLine("cannot open scenario file '" + fileName + "'");
    }

    string line;
    int lineNumber = 0;
    while (getline(file, line)) {
        lineNumber++;
        if (!readLine(line, lineNumber)) {
            file.close();
            return false;
        }
    }
    file.close();

    return checkEverything();
}

// pass 1: one line at a time

bool ScenarioLoader::readLine(string line, int lineNumber) {

    string words[12];
    int count = splitLine(line, words, 12);
    bool blank = (count == 0);
    bool comment = (count > 0 && words[0][0] == '#');

    if (seenEnd) {
        
        if (!blank && !comment && !warnedAfterEnd) {
            warning(lineNumber, "content after END is ignored");
            warnedAfterEnd = true;
        }
        return true;
    }
    if (blank || comment) {
        return true;
    }
    if (count > 12) {
        return error(lineNumber, "too many fields on one line");
    }

    string first = words[0];

    // keyword lines
    if (first == "SCENARIO") {
        return readScenarioLine(words, count, lineNumber);
    }
    if (first == "PARAM") {
        return readParamLine(words, count, lineNumber);
    }
    if (first == "END") {
        if (!closeSection()) {
            return false;
        }
        if (count != 1) {
            return error(lineNumber, "END must be alone on its line");
        }
        seenEnd = true;
        return true;
    }
    for (int i = 0; i < 5; i++) {
        if (first == sectionNames[i]) {
            return readSectionHeader(words, count, lineNumber);
        }
    }

    // record lines (they always start with a number)
    bool startsLikeNumber = (first[0] == '-' || (first[0] >= '0' && first[0] <= '9'));
    if (!startsLikeNumber) {
        return error(lineNumber, "unknown keyword '" + first + "'");
    }
    if (section == "") {
        return error(lineNumber, "record found outside any section: '" + first + "'");
    }

    found++;
    if (section == "LOCATIONS") {
        return readLocation(words, count, lineNumber);
    }
    if (section == "CONNECTIONS") {
        return readRoad(words, count, lineNumber);
    }
    if (section == "ROBOTS") {
        return readRobot(words, count, lineNumber);
    }
    if (section == "REQUESTS") {
        return readRequest(words, count, lineNumber);
    }
    return readEvent(words, count, lineNumber);
}

// the number of records must match the header
bool ScenarioLoader::closeSection() {
    if (section != "" && found != expected) {
        return errorNoLine(section + " expected " + to_string(expected) + " records but found " + to_string(found));
    }
    section = "";
    return true;
}

bool ScenarioLoader::readScenarioLine(string words[], int count, int line) {
    if (!closeSection()) {
        return false;
    }
    if (seenScenario) {
        return error(line, "more than one SCENARIO line");
    }
    if (count != 2) {
        return error(line, "SCENARIO needs exactly one name with no spaces");
    }
    seenScenario = true;
    sim->name = words[1];
    return true;
}

bool ScenarioLoader::readParamLine(string words[], int count, int line) {
    if (!closeSection()) {
        return false;
    }
    if (count != 3) {
        return error(line, "PARAM needs a key and a value (PARAM <key> <value>)");
    }

    int key = -1;
    for (int i = 0; i < 5; i++) {
        if (words[1] == paramNames[i]) {
            key = i;
        }
    }
    if (key == -1) {
        return error(line, "unknown PARAM key '" + words[1] + "'");
    }
    if (seenParam[key]) {
        return error(line, "PARAM " + words[1] + " is repeated");
    }

    int value = 0;
    if (!readNumber(words[2], "PARAM value", line, value)) {
        return false;
    }
    if (value < 0) {
        return error(line, "PARAM " + words[1] + " must be non-negative (got " + words[2] + ")");
    }
    if (words[1] == "speed" && value == 0) {
        return error(line, "PARAM speed must be greater than 0");
    }

    seenParam[key] = true;
    if (key == 0) {
        sim->maxSteps = value;
    }
    else if (key == 1) {
        sim->speed = value;
    }
    else if (key == 2) {
        sim->batteryPerCostUnit = value;
    }
    else if (key == 3) {
        sim->batteryPerWorkStep = value;
    }
    else {
        sim->rechargePerStep = value;
    }
    return true;
}

// remember the count and make the array
bool ScenarioLoader::readSectionHeader(string words[], int count, int line) {
    if (!closeSection()) {
        return false;
    }
    string word = words[0];

    int index = 0;
    for (int i = 0; i < 5; i++) {
        if (word == sectionNames[i]) {
            index = i;
        }
    }
    if (seenSection[index]) {
        return error(line, "section " + word + " appears more than once");
    }
    if (count != 2) {
        return error(line, "section header must be '" + word + " <count>'");
    }

    int n = 0;
    if (!readNumber(words[1], "record count", line, n)) {
        return false;
    }
    if (n < 0) {
        return error(line, "record count for " + word + " cannot be negative");
    }
    if (n > 20000) {
        return error(line, "record count for " + word + " is too large (at most 20000 records per section)");
    }

    seenSection[index] = true;
    section = word;
    expected = n;
    found = 0;

    if (word == "LOCATIONS") {
        sim->env.locations = new Location[n];
        sim->env.locationCount = n;
    }
    else if (word == "CONNECTIONS") {
        sim->env.roads = new Road[n];
        sim->env.roadCount = n;
    }
    else if (word == "ROBOTS") {
        sim->robots.list = new Robot[n];
        sim->robots.count = n;
    }
    else if (word == "REQUESTS") {
        sim->requests.list = new Request[n];
        sim->requests.count = n;
    }
    else {
        sim->events.list = new Event[n];
        sim->events.count = n;
    }
    return true;
}

// <id> <name> <type>
bool ScenarioLoader::readLocation(string words[], int count, int line) {
    if (count != 3) {
        return error(line, "location record needs 3 fields (id name type) but has " + to_string(count));
    }
    Location loc;
    if (!readNumber(words[0], "location id", line, loc.id)) {
        return false;
    }
    if (!isLocationType(words[2])) {
        return error(line, "location " + words[0] + " has unknown type '" + words[2] + "'");
    }
    loc.name = words[1];
    loc.type = words[2];
    loc.line = line;

    if (found <= expected) {
        sim->env.locations[found - 1] = loc;
    }
    return true;
}

// <id> <location_a> <location_b> <cost> <OPEN|BLOCKED>
bool ScenarioLoader::readRoad(string words[], int count, int line) {
    if (count != 5) {
        return error(line, "connection record needs 5 fields (id a b cost status) but has " + to_string(count));
    }
    Road road;
    if (!readNumber(words[0], "connection id", line, road.id)) {
        return false;
    }
    if (!readNumber(words[1], "location", line, road.aId)) {
        return false;
    }
    if (!readNumber(words[2], "location", line, road.bId)) {
        return false;
    }
    if (!readNumber(words[3], "cost", line, road.cost)) {
        return false;
    }
    if (road.aId == road.bId) {
        return error(line, "connection " + words[0] + " connects location " + words[1] + " to itself");
    }
    if (road.cost <= 0) {
        return error(line, "connection " + words[0] + " has cost " + words[3] + "; cost must be greater than 0");
    }
    if (words[4] == "OPEN") {
        road.blocked = false;
    }
    else if (words[4] == "BLOCKED") {
        road.blocked = true;
    }
    else {
        return error(line, "connection " + words[0] + " has unknown status '" + words[4] +
                     "' (expected OPEN or BLOCKED)");
    }
    road.line = line;

    if (found <= expected) {
        sim->env.roads[found - 1] = road;
    }
    return true;
}

// <id> <start_location> <capability> <max_battery> <initial_battery>
bool ScenarioLoader::readRobot(string words[], int count, int line) {
    if (count != 5) {
        return error(line, "robot record needs 5 fields (id start capability max_battery initial_battery) but has " +
                     to_string(count));
    }
    Robot rob;
    int maxBattery = 0;
    int initialBattery = 0;
    if (!readNumber(words[0], "robot id", line, rob.id)) {
        return false;
    }
    if (!readNumber(words[1], "start location", line, rob.startId)) {
        return false;
    }
    if (!isCapability(words[2])) {
        return error(line, "robot " + words[0] + " has unknown capability '" + words[2] + "'");
    }
    if (!readNumber(words[3], "max_battery", line, maxBattery)) {
        return false;
    }
    if (!readNumber(words[4], "initial_battery", line, initialBattery)) {
        return false;
    }
    if (maxBattery <= 0) {
        return error(line, "robot " + words[0] + " has max_battery " + words[3] + "; it must be greater than 0");
    }
    if (initialBattery < 0 || initialBattery > maxBattery) {
        return error(line, "robot " + words[0] + " has initial_battery " + words[4] +
                     "; it must be between 0 and max_battery (" + words[3] + ")");
    }
    rob.capability = words[2];
    rob.maxBattery = maxBattery;
    rob.battery = initialBattery;
    rob.line = line;

    if (found <= expected) {
        sim->robots.list[found - 1] = rob;
    }
    return true;
}

// <id> <report_time> <location> <category> <urgency> <duration_steps>
bool ScenarioLoader::readRequest(string words[], int count, int line) {
    if (count != 6) {
        return error(line, "request record needs 6 fields (id report_time location category urgency duration_steps) "
                     "but has " + to_string(count));
    }
    Request req;
    if (!readNumber(words[0], "request id", line, req.id)) {
        return false;
    }
    if (!readNumber(words[1], "report_time", line, req.reportTime)) {
        return false;
    }
    if (!readNumber(words[2], "location", line, req.locationId)) {
        return false;
    }
    if (words[3] == "GENERAL") {
        return error(line, "request " + words[0] + " has category GENERAL, which is not allowed for requests");
    }
    if (!isCategory(words[3])) {
        return error(line, "request " + words[0] + " has unknown category '" + words[3] + "'");
    }
    if (!readNumber(words[4], "urgency", line, req.urgency)) {
        return false;
    }
    if (!readNumber(words[5], "duration_steps", line, req.duration)) {
        return false;
    }
    if (req.reportTime < 0) {
        return error(line, "request " + words[0] + " has negative report_time " + words[1]);
    }
    if (req.urgency < 1 || req.urgency > 5) {
        return error(line, "request " + words[0] + " has urgency " + words[4] + "; it must be 1-5");
    }
    if (req.duration < 1) {
        return error(line, "request " + words[0] + " has duration_steps " + words[5] + "; it must be at least 1");
    }
    req.category = words[3];
    req.line = line;

    if (found <= expected) {
        sim->requests.list[found - 1] = req;
    }
    return true;
}

// <time> <TYPE> <id> [new_urgency]
bool ScenarioLoader::readEvent(string words[], int count, int line) {
    if (count < 3) {
        return error(line, "event record needs at least 3 fields (time TYPE id) but has " + to_string(count));
    }
    Event e;
    if (!readNumber(words[0], "event time", line, e.time)) {
        return false;
    }
    if (e.time < 0) {
        return error(line, "event time " + words[0] + " is negative");
    }
    if (!isEventType(words[1])) {
        return error(line, "unknown event type '" + words[1] + "'");
    }
    e.type = words[1];

    if (e.type == "SET_URGENCY") {
        if (count != 4) {
            return error(line, "SET_URGENCY needs 2 arguments but has " + to_string(count - 2));
        }
    }
    else if (count != 3) {
        return error(line, e.type + " needs 1 argument but has " + to_string(count - 2));
    }

    if (!readNumber(words[2], "event argument", line, e.id)) {
        return false;
    }
    if (e.type == "SET_URGENCY") {
        if (!readNumber(words[3], "new urgency", line, e.newUrgency)) {
            return false;
        }
        if (e.newUrgency < 1 || e.newUrgency > 5) {
            return error(line, "SET_URGENCY new urgency " + words[3] + " must be 1-5");
        }
    }
    e.line = line;

    if (found <= expected) {
        sim->events.list[found - 1] = e;
    }
    return true;
}

// pass 2: checks that need the whole file

bool ScenarioLoader::checkEverything() {
    if (!closeSection()) {
        return false;
    }
    if (!seenEnd) {
        return errorNoLine("missing END line at the end of the file");
    }
    if (!seenScenario) {
        return errorNoLine("missing SCENARIO line");
    }
    for (int i = 0; i < 5; i++) {
        if (!seenParam[i]) {
            return errorNoLine("missing PARAM " + paramNames[i]);
        }
    }
    for (int i = 0; i < 5; i++) {
        if (!seenSection[i]) {
            return errorNoLine("missing " + sectionNames[i] + " section");
        }
    }

    if (!checkLocations() || !checkRoads() || !checkRobots() || !checkRequests() || !checkEvents()) {
        return false;
    }

    timeWarnings();
    sim->events.sortByTime();
    sim->env.buildGraph();
    return true;
}

bool ScenarioLoader::checkLocations() {
    Environment &env = sim->env;
    for (int i = 0; i < env.locationCount; i++) {
        for (int j = 0; j < i; j++) {
            if (env.locations[i].id == env.locations[j].id) {
                return error(env.locations[i].line, "duplicate location ID " + to_string(env.locations[i].id));
            }
        }
    }
    return true;
}

bool ScenarioLoader::checkRoads() {
    Environment &env = sim->env;
    for (int i = 0; i < env.roadCount; i++) {
        Road &road = env.roads[i];
        road.a = env.findLocation(road.aId);
        if (road.a == -1) {
            return error(road.line, "connection " + to_string(road.id) + " refers to unknown location " +
                         to_string(road.aId));
        }
        road.b = env.findLocation(road.bId);
        if (road.b == -1) {
            return error(road.line, "connection " + to_string(road.id) + " refers to unknown location " +
                         to_string(road.bId));
        }

        // compare with every earlier road
        for (int j = 0; j < i; j++) {
            Road &other = env.roads[j];
            if (road.id == other.id) {
                return error(road.line, "duplicate connection ID " + to_string(road.id));
            }
            bool samePair = (road.aId == other.aId && road.bId == other.bId) ||
                            (road.aId == other.bId && road.bId == other.aId);
            if (samePair) {
                return error(road.line, "connection " + to_string(road.id) + " repeats the pair of locations " +
                             to_string(road.aId) + " and " + to_string(road.bId) +
                             " (already used by connection " + to_string(other.id) + ")");
            }
        }
    }
    return true;
}

bool ScenarioLoader::checkRobots() {
    RobotManager &robots = sim->robots;
    for (int i = 0; i < robots.count; i++) {
        Robot &rob = robots.list[i];
        rob.location = sim->env.findLocation(rob.startId);
        if (rob.location == -1) {
            return error(rob.line, "robot " + to_string(rob.id) + " starts at unknown location " +
                         to_string(rob.startId));
        }
        for (int j = 0; j < i; j++) {
            if (rob.id == robots.list[j].id) {
                return error(rob.line, "duplicate robot ID " + to_string(rob.id));
            }
        }
    }
    return true;
}

bool ScenarioLoader::checkRequests() {
    RequestManager &requests = sim->requests;
    for (int i = 0; i < requests.count; i++) {
        Request &req = requests.list[i];
        req.location = sim->env.findLocation(req.locationId);
        if (req.location == -1) {
            return error(req.line, "request " + to_string(req.id) + " refers to unknown location " +
                         to_string(req.locationId));
        }
        for (int j = 0; j < i; j++) {
            if (req.id == requests.list[j].id) {
                return error(req.line, "duplicate request ID " + to_string(req.id));
            }
        }
    }
    return true;
}

// events are checked last, after all other sections are loaded
bool ScenarioLoader::checkEvents() {
    for (int i = 0; i < sim->events.count; i++) {
        Event &e = sim->events.list[i];

        if (e.type == "BLOCK" || e.type == "UNBLOCK") {
            e.target = sim->env.findRoad(e.id);
            if (e.target == -1) {
                return error(e.line, e.type + " refers to unknown connection " + to_string(e.id));
            }
        }
        else if (e.type == "STATION_DOWN" || e.type == "STATION_UP") {
            e.target = sim->env.findLocation(e.id);
            if (e.target == -1) {
                return error(e.line, e.type + " refers to unknown location " + to_string(e.id));
            }
            if (sim->env.locations[e.target].type != "CHARGING") {
                return error(e.line, e.type + " target location " + to_string(e.id) + " is " +
                             sim->env.locations[e.target].type + ", not a CHARGING location");
            }
        }
        else if (e.type == "ROBOT_OFFLINE" || e.type == "ROBOT_ONLINE") {
            e.target = sim->robots.find(e.id);
            if (e.target == -1) {
                return error(e.line, e.type + " refers to unknown robot " + to_string(e.id));
            }
        }
        else {
            e.target = sim->requests.find(e.id);
            if (e.target == -1) {
                return error(e.line, "SET_URGENCY refers to unknown request " + to_string(e.id));
            }
        }
    }
    return true;
}

// request or event at or after max_steps is loaded but never takes
// effect. This is not an error, only a warning.
void ScenarioLoader::timeWarnings() {
    for (int i = 0; i < sim->requests.count; i++) {
        Request &req = sim->requests.list[i];
        if (req.reportTime >= sim->maxSteps) {
            warning(req.line, "request " + to_string(req.id) + " is reported at t = " + to_string(req.reportTime) +
                    ", at or after max_steps (" + to_string(sim->maxSteps) + "); it will never be released");
        }
    }
    for (int i = 0; i < sim->events.count; i++) {
        Event &e = sim->events.list[i];
        if (e.time >= sim->maxSteps) {
            warning(e.line, "event at t = " + to_string(e.time) + " (" + e.type + " " + to_string(e.id) +
                    ") is at or after max_steps (" + to_string(sim->maxSteps) + "); it will never be applied");
        }
    }
}
