#include "environment.h"

Environment::Environment() {
    locations = nullptr;
    locationCount = 0;
    roads = nullptr;
    roadCount = 0;
    adjList = nullptr;
    dist = nullptr;
    prevLocation = nullptr;
    prevRoad = nullptr;
    visited = nullptr;
}

Environment::~Environment() {
    if (adjList != nullptr) {
        for (int i = 0; i < locationCount; i++) {
            EdgeNode* current = adjList[i];
            while (current != nullptr) {
                EdgeNode* temp = current;
                current = current->next;
                delete temp;
            }
        }
    }
    delete[] adjList;
    delete[] dist;
    delete[] prevLocation;
    delete[] prevRoad;
    delete[] visited;
    delete[] locations;
    delete[] roads;
}

int Environment::findLocation(int id) {
    for (int i = 0; i < locationCount; i++) {
        if (locations[i].id == id) {
            return i;
        }
    }
    return -1;
}

int Environment::findRoad(int id) {
    for (int i = 0; i < roadCount; i++) {
        if (roads[i].id == id) {
            return i;
        }
    }
    return -1;
}

string Environment::label(int index) {
    return locations[index].name + "(" + to_string(locations[index].id) + ")";
}

int Environment::countBlocked() {
    int count = 0;
    for (int i = 0; i < roadCount; i++) {
        if (roads[i].blocked) {
            count++;
        }
    }
    return count;
}

int Environment::otherEnd(int road, int location) {
    if (roads[road].a == location) {
        return roads[road].b;
    }
    return roads[road].a;
}

void Environment::buildGraph() {
    adjList = new EdgeNode*[locationCount];
    dist = new long long[locationCount];
    prevLocation = new int[locationCount];
    prevRoad = new int[locationCount];
    visited = new bool[locationCount];

    for (int i = 0; i < locationCount; i++) {
        adjList[i] = nullptr;
    }
    for (int r = 0; r < roadCount; r++) {
        addEdge(roads[r].a, roads[r].b, r);
        addEdge(roads[r].b, roads[r].a, r);
    }
}

void Environment::addEdge(int from, int to, int road) {
    EdgeNode* newNode = new EdgeNode(road, to);

    if (adjList[from] == nullptr) {
        adjList[from] = newNode;
        return;
    }
    EdgeNode* current = adjList[from];
    while (current->next != nullptr) {
        current = current->next;
    }
    current->next = newNode;
}

void Environment::dijkstra(int source, int target) {
    for (int i = 0; i < locationCount; i++) {
        dist[i] = -1;
        prevLocation[i] = -1;
        prevRoad[i] = -1;
        visited[i] = false;
    }
    dist[source] = 0;

    for (int round = 0; round < locationCount; round++) {
        int best = -1;
        for (int i = 0; i < locationCount; i++) {
            if (visited[i] || dist[i] == -1) {
                continue;
            }
            if (best == -1 || dist[i] < dist[best] ||
                (dist[i] == dist[best] && locations[i].id < locations[best].id)) {
                best = i;
            }
        }

        if (best == -1) {
            break;         
        }
        visited[best] = true;
        if (best == target) {
            break;        
        }

        EdgeNode* current = adjList[best];
        while (current != nullptr) {
            int r = current->road;
            int n = current->neighbour;

            if (!roads[r].blocked && !visited[n]) {     // blocked roads are skipped
                long long newDist = dist[best] + roads[r].cost;
                if (dist[n] == -1 || newDist < dist[n]) {
                    dist[n] = newDist;
                    prevLocation[n] = best;
                    prevRoad[n] = r;
                }
            }
            current = current->next;
        }
    }
}

int* Environment::routeToSource(int start, int &count) {
    count = 0;
    int current = start;
    while (prevLocation[current] != -1) {
        count++;
        current = prevLocation[current];
    }

    int* route = new int[count + 1];
    current = start;
    for (int i = 0; i < count; i++) {
        route[i] = prevRoad[current];
        current = prevLocation[current];
    }
    return route;
}

int* Environment::routeFromSource(int target, int &count) {
    int* route = routeToSource(target, count);

    int left = 0;
    int right = count - 1;
    while (left < right) {
        int temp = route[left];
        route[left] = route[right];
        route[right] = temp;
        left++;
        right--;
    }
    return route;
}
