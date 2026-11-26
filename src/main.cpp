
#include <fstream>
#include <iostream>
#include <string>
#include "scenario_loader.h"
#include "simulation.h"
using namespace std;

string askFileName(string question, string defaultName) {
    cout << question << " (press enter for " << defaultName << "): ";

    string name = "";
    getline(cin, name);
    while (name.length() > 0 && (name[name.length() - 1] == ' ' || name[name.length() - 1] == '\r')) {
        name = name.substr(0, name.length() - 1);
    }
    if (name == "") {
        name = defaultName;
    }
    return name;
}

int main() {
    cout << "AI RESCUE ROBOTS" << endl;

    string scenarioFile = askFileName("Scenario file", "data/scenario_provided.txt");
    string recordFile = askFileName("Record file", "output/simulation_record.txt");
    cout << endl;
    cout << "Loading scenario file: " << scenarioFile << endl;

    Simulation sim;
    ScenarioLoader loader;
    if (!loader.load(scenarioFile, sim)) {
        cout << "Scenario Rejected, the simulation has not started" << endl;
        return 0;
    }
    cout << "Loaded the scenario: '" << sim.name << "': ";
    sim.printSummary(cout);
    cout << endl;
    cout << "Warnings: " << loader.warnings << endl;

    ofstream record(recordFile);
    if (!record.is_open()) {
        cout << "Error: cannot create the record file '" << recordFile << "'" << endl;
        return 0;
    }
    record << "AI Rescue Robots Record\n";
    record << "Scenario file: " << scenarioFile << "\n";
    record << "Name: " << sim.name << "\n";
    record << "Loaded: ";
    sim.printSummary(record);
    record << endl;
    record << "Warnings while loading: " << loader.warnings << "\n\n";
    sim.printLoadedData(record);

    sim.run(record);

    sim.printStatistics(record);
    record.close();

    cout << "Simulation finished: " << sim.maxSteps << " steps (max_steps reached)." << endl;
    cout << "Simulation record written to: " << recordFile << endl;
    sim.printStatistics(cout);
    return 0;
}
