//   Rescue Request Manager
// dynamically allocated request records
// PRIORITY QUEUE of pending requests

#ifndef RESCUE_REQUEST_H
#define RESCUE_REQUEST_H

#include <string>
using namespace std;

struct Request {
    int id;
    int reportTime;
    int locationId;
    string category;        // MEDICAL, FIRE, SUPPLY or SEARCH
    int urgency;
    int duration;
    int line;


    int location;           // position in the locations array
    string state;           // NOT_REPORTED, PENDING, ASSIGNED, IN_PROGRESS, COMPLETED, FAILED
    int robot;              // position of its robot
    int workDone;           // work steps finished so far


    int reassignments;
    int assignTime;         // first time it was assigned
    int completeTime;       // -1 if not completed
    int completedBy;        // robot ID

    Request() {
        id = 0;
        reportTime = 0;
        locationId = 0;
        category = "";
        urgency = 1;
        duration = 1;
        line = 0;
        location = -1;
        state = "NOT_REPORTED";
        robot = -1;
        workDone = 0;
        reassignments = 0;
        assignTime = -1;
        completeTime = -1;
        completedBy = -1;
    }
};

class RequestManager {
public:
    Request* list;
    int count;

    RequestManager();
    ~RequestManager();

    int find(int id);       // position in the array
};


class RequestHeap {
public:
    int* data;              // data[i] = position of a request in the requests array
    int size;
    Request* requests;      // the array the positions point into

    RequestHeap();
    ~RequestHeap();

    void setup(Request* list, int capacity);

    int parent(int i) { return (i - 1) / 2; }
    int leftChild(int i) { return 2 * i + 1; }
    int rightChild(int i) { return 2 * i + 2; }

    bool isEmpty();
    bool higherPriority(int a, int b);
    void swapValues(int i, int j);
    void siftUp(int i);
    void siftDown(int i);

    void insert(int request);
    int removeTop();
    void rebuild();
};

#endif
