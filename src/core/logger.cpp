#include "logger.h"
#include "util.h"
#include <fstream>
using namespace std;

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream file(filename);
    if (!file.is_open()) return false;

    file << "PLAYER_FLOOR: " << playerFloor << endl;
    file << "PLAYER_ROOM: " << playerRoom << endl;
    file << "ENERGY: " << energy << endl;
    file << "TIME: " << time << endl;
    file << "SCORE: " << score << endl;
    file << "EMERGENCY_TRIPS: " << emergencyTripsLeft << endl;
    file << "INVENTORY_COUNT: " << inventoryCount << endl;
    file << "INVENTORY:";
    for (int i = 0; i < inventoryCount; i++) 
    file << " " << inventory[i];
    file << endl;
    file << "OBJECTIVES:";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) file << " 1";
        else file << " 0";
    }
    file << endl;
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << "ROOM " << (f + 1) << " " << (r + 1) << " " << entityCounts[f][r];
            for (int e = 0; e < entityCounts[f][r]; e++) file << " " << roomEntities[f][r][e];
            file << endl;
        }
    }
    file.close();
    return !file.fail();
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    char label[MAX_NAME_LEN];
    int tFloor, tRoom, tEnergy, tTime, tScore, tTrips, tInvCount;
    char tInv[MAX_INVENTORY_CAPACITY];
    bool tObj[NUM_OBJECTIVES];
    char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCount[NUM_FLOORS][ROOMS_PER_FLOOR];

    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tFloor) || !stringEquals(label, "PLAYER_FLOOR:")) 
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tRoom) || !stringEquals(label, "PLAYER_ROOM:")) 
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tEnergy) || !stringEquals(label, "ENERGY:"))
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tTime) || !stringEquals(label, "TIME:")) 
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tScore) || !stringEquals(label, "SCORE:")) 
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tTrips) || !stringEquals(label, "EMERGENCY_TRIPS:")) 
    return false;
    file.width(MAX_NAME_LEN);
    if (!(file >> label >> tInvCount) || !stringEquals(label, "INVENTORY_COUNT:")) 
    return false;
    if (tInvCount < 0 || tInvCount > MAX_INVENTORY_CAPACITY) 
    return false;

    file.width(MAX_NAME_LEN);
    if (!(file >> label) || !stringEquals(label, "INVENTORY:")) 
    return false;
    for (int i = 0; i < tInvCount; i++) {
        if (!(file >> tInv[i])) return false;
    }

    file.width(MAX_NAME_LEN);
    if (!(file >> label) || !stringEquals(label, "OBJECTIVES:")) 
    return false;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        int value;
        if (!(file >> value)) return false;
        tObj[i] = (value == 1);
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int fl, rm, cnt;
            file.width(MAX_NAME_LEN);
            if (!(file >> label >> fl >> rm >> cnt)) 
            return false;
            if (!stringEquals(label, "ROOM") || fl != f + 1 || rm != r + 1)
            return false;
            if (cnt < 0 || cnt > MAX_ENTITIES_PER_ROOM) 
            return false;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) tEnt[f][r][e] = ENT_NONE;
            for (int e = 0; e < cnt; e++) {
                if (!(file >> tEnt[f][r][e]))
                return false;
            }
            tCount[f][r] = cnt;
        }
    }

    if (tFloor < 1 || tFloor > NUM_FLOORS || tRoom < 1 || tRoom > ROOMS_PER_FLOOR) 
    return false;
    if (tEnergy < 0 || tEnergy > MAX_ENERGY || tTime < 0 || tTime > MAX_TIME) 
    return false;
    if (tTrips < 0 || tTrips > 3 || tScore < 0)
    return false;

    playerFloor = tFloor;
    playerRoom = tRoom;
    energy = tEnergy;
    time = tTime;
    score = tScore;
    emergencyTripsLeft = tTrips;
    inventoryCount = tInvCount;
    for (int i = 0; i < tInvCount; i++) inventory[i] = tInv[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = tObj[i];
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = tCount[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = tEnt[f][r][e];
        }
    }

    file.close();
    return true;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file(filename);
    if (!file.is_open()) 
    return;

    const char* names[NUM_OBJECTIVES] = {
        "Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found",
        "Cabinet unlocked (427)", "Train Key acquired", "Fuse collected", "Fuse installed",
        "Lift Pass collected", "Lift 2 operational", "Passenger rescued", "Cat Carrier collected",
        "Cat secured", "Train prepared and boarded", "Mission won", "Mission failed"
    };

    file << "=========== THE LAST TRAIN - GAME SUMMARY ===========" << endl;
    if (victory) file << "Result: VICTORY" << endl;
    else if (objectives[OBJ_MISSION_FAILED]) file << "Result: DEFEAT (ran out of Energy or Time)" << endl;
    else file << "Result: INCOMPLETE (session ended early)" << endl;

    file << "Final Score: " << score << " / 520" << endl;
    file << "Remaining Energy: " << remainingEnergy << endl;
    file << "Remaining Time: " << remainingTime << endl;

    file << endl << "Objective Checklist:" << endl;
    for (int i = 0; i < OBJ_MISSION_WON; i++) {
        if (objectives[i]) file << "  [X] ";
        else file << "  [ ] ";
        file << names[i] << endl;
    }
    file.close();
}

