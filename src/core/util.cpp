#include "util.h"
#include<iostream>
using namespace std;
int clampInt(int val, int minVal, int maxVal);
{
if(val<minVal)
return minVal;
if(val>maxVal)
return maxVal;
else
return val;
}
static bool isSpacechar(char c)
{
return c==' ' || c=='\t' || c=='\n';
}
void trimWhitespace(char* str);
{
    if (str == 0) return;
    int start = 0;
    while (isSpaceChar(str[start])) start++;
    int end = start;
    while (str[end] != '\0') end++;
    while (end > start && isSpaceChar(str[end - 1])) end--;
    int k = 0;
    for (int i = start; i < end; i++) {
        str[k] = str[i];
        k++;
    }
    str[k] = '\0';
}
bool stringEquals(const char* a, const char* b) 
{
    if (a == 0 || b == 0) 
    return false;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') 
    {
        if (a[i] != b[i]) 
        return false;
        i++;
    }
    return a[i] == b[i];
}

void printHeader(const char* title)
{
    cout << "\n===== " << title << " =====\n" << endl;
}

void clearScreen() 
{
    for (int i = 0; i < 30; i++) 
    cout << "\n";
}

