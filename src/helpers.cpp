#include "helpers.h"

int splitLine(string line, string words[], int maxWords) {
    int count = 0;
    string word = "";
    int length = line.length();

    for (int i = 0; i <= length; i++) {
        char c = ' ';
        if (i < length) {
            c = line[i];
        }

        if (c == ' ' || c == '\t' || c == '\r') {
            if (word != "") {
                if (count < maxWords) {
                    words[count] = word;
                }
                count++;
                word = "";
            }
        }
        else {
            word += c;
        }
    }
    return count;
}

bool toNumber(string text, int &value) {
    int length = text.length();
    int i = 0;
    bool negative = false;

    if (length > 0 && text[0] == '-') {
        negative = true;
        i = 1;
    }
    if (i == length) {
        return false;              
    }

    int result = 0;
    while (i < length) {
        if (text[i] < '0' || text[i] > '9') {
            return false;          
        }
        result = result * 10 + (text[i] - '0');
        if (result > 1000000) {
            return false;          
        }
        i++;
    }

    if (negative) {
        result = -result;
    }
    value = result;
    return true;
}

bool isLocationType(string word) {
    return word == "JUNCTION" || word == "BUILDING" || word == "HOSPITAL" || word == "DEPOT" || word == "CHARGING" || word == "COMMAND";
}

bool isCategory(string word) {
    return word == "MEDICAL" || word == "FIRE" || word == "SUPPLY" || word == "SEARCH";
}

bool isCapability(string word) {
    return isCategory(word) || word == "GENERAL";
}

bool isEventType(string word) {
    return word == "BLOCK" || word == "UNBLOCK" || word == "STATION_DOWN" ||word == "STATION_UP" || word == "SET_URGENCY" || word == "ROBOT_OFFLINE" ||
           word == "ROBOT_ONLINE";
}

bool canServe(string capability, string category) {
    return capability == "GENERAL" || capability == category;
}

bool robotChangeAllowed(string from, string to) {
    if (from == to) {
        return false;
    }
    if (from == "AVAILABLE") {
        return true;  
    }
    if (from == "TRAVELLING") {
        return to == "PERFORMING" || to == "AVAILABLE" || to == "OFFLINE";
    }
    if (from == "RETURNING") {
        return to == "RECHARGING" || to == "AVAILABLE" || to == "OFFLINE";
    }
    if (from == "PERFORMING") {
        return to == "AVAILABLE" || to == "OFFLINE";
    }
    if (from == "RECHARGING") {
        return to == "AVAILABLE" || to == "TRAVELLING" || to == "PERFORMING" || to == "OFFLINE";
    }
    if (from == "OFFLINE") {
        return to == "AVAILABLE";
    }
    return false;
}


bool requestChangeAllowed(string from, string to) {
    if (from == "NOT_REPORTED") {
        return to == "PENDING" || to == "FAILED";
    }
    if (from == "PENDING") {
        return to == "ASSIGNED";
    }
    if (from == "ASSIGNED") {
        return to == "IN_PROGRESS" || to == "PENDING";
    }
    if (from == "IN_PROGRESS") {
        return to == "COMPLETED" || to == "PENDING";
    }
    return false;    //completed and failed requests never change 
}
