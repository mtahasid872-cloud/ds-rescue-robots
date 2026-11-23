//  Rescue Request Manager
#include "rescue_request.h"

RequestManager::RequestManager() {
    list = nullptr;
    count = 0;
}

RequestManager::~RequestManager() {
    delete[] list;
}

int RequestManager::find(int id) {
    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            return i;
        }
    }
    return -1;
}


RequestHeap::RequestHeap() {
    data = nullptr;
    size = 0;
    requests = nullptr;
}

RequestHeap::~RequestHeap() {
    delete[] data;
}

void RequestHeap::setup(Request* list, int capacity) {
    delete[] data;
    data = new int[capacity + 1];
    size = 0;
    requests = list;
}

bool RequestHeap::isEmpty() {
    return size == 0;
}

bool RequestHeap::higherPriority(int a, int b) {
    if (requests[a].urgency != requests[b].urgency) {
        return requests[a].urgency > requests[b].urgency;
    }
    if (requests[a].reportTime != requests[b].reportTime) {
        return requests[a].reportTime < requests[b].reportTime;
    }
    return requests[a].id < requests[b].id;
}

void RequestHeap::swapValues(int i, int j) {
    int temp = data[i];
    data[i] = data[j];
    data[j] = temp;
}

void RequestHeap::siftUp(int i) {
    while (i > 0 && higherPriority(data[i], data[parent(i)])) {
        swapValues(i, parent(i));
        i = parent(i);
    }
}

void RequestHeap::siftDown(int i) {
    while (true) {
        int best = i;
        int left = leftChild(i);
        int right = rightChild(i);

        if (left < size && higherPriority(data[left], data[best])) {
            best = left;
        }
        if (right < size && higherPriority(data[right], data[best])) {
            best = right;
        }
        if (best == i) {
            break;
        }
        swapValues(i, best);
        i = best;
    }
}

void RequestHeap::insert(int request) {
    data[size] = request;
    siftUp(size);
    size++;
}

int RequestHeap::removeTop() {
    if (size == 0) {
        return -1;
    }
    int top = data[0];
    data[0] = data[size - 1];
    size--;
    siftDown(0);
    return top;
}

// After SET_URGENCY a request may be in the wrong place
void RequestHeap::rebuild() {
    for (int i = size / 2 - 1; i >= 0; i--) {
        siftDown(i);
    }
}
