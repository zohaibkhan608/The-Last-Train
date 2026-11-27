#include "physics.h"
#include "util.h"
#include "switches.h"
#include <iostream>
using namespace std;
 
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
    outConnType = CONN_NONE;
 
    if (fromF < 1 || fromF > NUM_FLOORS || fromR < 1 || fromR > ROOMS_PER_FLOOR)
    {
        return false;
    }
    if (toF < 1 || toF > NUM_FLOORS || toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }
    if (fromF == toF && fromR == toR)
    {
        return false;
    }
 
    
    if (fromF == toF)
    {
        int d = fromR - toR;
        if (d < 0)
        {
            d = -d;
        }
        if (d != 1)
        {
            return false;
        }
 
        int roomleft;
        if (fromR < toR)
        {
            roomleft = fromR;
        }
        else
        {
            roomleft = toR;
        }
 
        char s = horizontalConn[fromF - 1][roomleft - 1];
        outConnType = s;
        if (s == CONN_DOOR || s == CONN_WINDOW || s == CONN_LOCKED_DOOR)
        {
            return true;
        }
        return false;
    }
 
    if (fromR == 1 && toR == 1)
    {
        int lowfloor;
        int highfloor;
        if (fromF < toF)
        {
            lowfloor = fromF;
            highfloor = toF;
        }
        else
        {
            lowfloor = toF;
            highfloor = fromF;
        }
        if (lowfloor == 1 && highfloor == 2)
        {
            outConnType = CONN_STAIRS;
            return true;
        }
        if (lowfloor == 2 && highfloor == 3)
        {
            outConnType = CONN_STAIRS;
            return true;
        }
        if (lowfloor == 4 && highfloor == 5)
        {
            outConnType = CONN_STAIRS;
            return true;
        }
        return false;
    }
    if ((fromR == 2 || fromR == 3) && (toR == 2 || toR == 3))
    {
        if (canUseLift1(fromF, toF))
        {
            outConnType = CONN_LIFT1;
            return true;
        }
    }
    if (fromR == 4 && toR == 4)
    {
        if (canUseLift2(fromF, toF, true, 0))
        {
            outConnType = CONN_LIFT2;
            return true;
        }
    }
    return false;
}
 
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }
    if (connType == CONN_LOCKED_DOOR)
    {
        if (unlockFloor3Door(inventory, inventoryCount))
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    if (connType == CONN_LIFT2)
    {
        if (lift2Operational)
        {
            return true;
        }
        else if (emergencyTripsLeft > 0)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == CONN_STAIRS || connType == CONN_LIFT1)
    {
        return true;
    }
    return false;
}
 
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
    energy = energy + deltaEnergy;
    time = time + deltaTime;
    energy = clampInt(energy, 0, MAX_ENERGY);
    time = clampInt(time, 0, MAX_TIME);
}
 
void applyScoreDelta(int& score, int deltaScore)
{
    score = score + deltaScore;
}
 
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            return true;
        }
    }
    return false;
}
 
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false;
    }
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}
 
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }
            inventoryCount--;
            return true;
        }
    }
    return false;
}
 
