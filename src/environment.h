#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include <string>
using namespace std;

struct Location {
    int id;
    string name;
    string type;            
    bool stationWorking;    
    int line;               

    Location() {
        id = 0;
        name = "";
        type = "";
        stationWorking = true;
        line = 0;
    }
};

struct Road {
    int id;
    int aId;       
    int bId;
    int a;        
    int b;
    int cost;
    bool blocked;
    int line;

    Road() {
        id = 0;
        aId = 0;
        bId = 0;
        a = -1;
        b = -1;
        cost = 0;
        blocked = false;
        line = 0;
    }
};


struct EdgeNode {
    int road;          
    int neighbour;     
    EdgeNode* next;

    EdgeNode(int r, int n) {
        road = r;
        neighbour = n;
        next = nullptr;
    }
};

class Environment {
public:
    Location* locations;
    int locationCount;
    Road* roads;
    int roadCount;

    EdgeNode** adjList;    

   
    long long* dist;        
    int* prevLocation;     
    int* prevRoad;         
    bool* visited;

    Environment();
    ~Environment();

    int findLocation(int id);      
    int findRoad(int id);          
    string label(int index);       
    int countBlocked();
    int otherEnd(int road, int location);

    void buildGraph();
    void addEdge(int from, int to, int road);

    void dijkstra(int source, int target);

    int* routeToSource(int start, int &count);     
    int* routeFromSource(int target, int &count);  
};

#endif
