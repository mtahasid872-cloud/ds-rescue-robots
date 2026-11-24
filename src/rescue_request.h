#pragma once

#include <string>
using namespace std;

struct Request {
    int id;
    int reportTime;
    int locationId;
    string category;        
    int urgency;
    int duration;
    int line;
    int location;           
    string state;           
    int robot;            
    int workDone;          
    int reassignments;
    int assignTime;         
    int completeTime;       
    int completedBy;        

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

    int find(int id);      
};


class RequestHeap {
public:
    int* data;              
    int size;
    Request* requests;      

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
