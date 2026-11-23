#ifndef EVENT_MANAGER_H
#define EVENT_MANAGER_H

#include <string>
using namespace std;

struct Event {
    int time;
    string type;       
                       
    int id;             
    int newUrgency;    
    int target;         
    int line;

    Event() {
        time = 0;
        type = "";
        id = 0;
        newUrgency = 0;
        target = -1;
        line = 0;
    }
};

class EventManager {
public:
    Event* list;
    int count;
    int next;

    EventManager();
    ~EventManager();

    void sortByTime();
    void mergeSort(Event* temp, int left, int right);
    void merge(Event* temp, int left, int middle, int right);

    bool hasDue(int now);       
};

#endif
