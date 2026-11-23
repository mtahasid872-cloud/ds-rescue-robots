#include "event_manager.h"

EventManager::EventManager() {
    list = nullptr;
    count = 0;
    next = 0;
}

EventManager::~EventManager() {
    delete[] list;
}

void EventManager::sortByTime() {
    if (count < 2) {
        return;
    }
    Event* temp = new Event[count];
    mergeSort(temp, 0, count - 1);
    delete[] temp;
}

void EventManager::mergeSort(Event* temp, int left, int right) {
    if (left >= right) {
        return;
    }
    int middle = (left + right) / 2;
    mergeSort(temp, left, middle);
    mergeSort(temp, middle + 1, right);
    merge(temp, left, middle, right);
}

void EventManager::merge(Event* temp, int left, int middle, int right) {
    int i = left;
    int j = middle + 1;
    int k = left;

    while (i <= middle && j <= right) {
        if (list[i].time <= list[j].time) {
            temp[k] = list[i];
            i++;
        }
        else {
            temp[k] = list[j];
            j++;
        }
        k++;
    }
    while (i <= middle) {
        temp[k] = list[i];
        i++;
        k++;
    }
    while (j <= right) {
        temp[k] = list[j];
        j++;
        k++;
    }
    for (int x = left; x <= right; x++) {
        list[x] = temp[x];
    }
}

bool EventManager::hasDue(int now) {
    return next < count && list[next].time <= now;
}
