#ifndef HELPERS_H
#define HELPERS_H

#include <string>
using namespace std;

int splitLine(string line, string words[], int maxWords);
bool toNumber(string text, int &value);

bool isLocationType(string word);   
bool isCategory(string word);       
bool isCapability(string word);     
bool isEventType(string word);      
bool canServe(string capability, string category);

bool robotChangeAllowed(string from, string to);
bool requestChangeAllowed(string from, string to);

#endif
