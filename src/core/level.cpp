#include "level.h"
#include "util.h"
#include "level.h"
#include "physics.h"
#include "util.h"
#include <cstdio>
using namespace std;

static bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

const char* getEntityName(char s) {
    if (s == ENT_MASTER_KEY)        return "Master Key";
    if (s == ENT_ENERGY_PACK)       return "Energy Pack";
    if (s == ENT_EMERGENCY_TOOLKIT) return "Emergency Toolkit";
    if (s == ENT_CLUE_4)            return "Clue Digit 4";
    if (s == ENT_FUSE)              return "Fuse";
    if (s == ENT_CAT)               return "Cat";
    if (s == ENT_CONTROL_PANEL)     return "Control Panel";
    if (s == ENT_LIFT_PASS)         return "Lift Pass";
    if (s == ENT_PASSENGER)         return "Injured Passenger";
    if (s == ENT_MEDICAL_KIT)       return "Medical Kit";
    if (s == ENT_EMERGENCY_CARD)    return "Emergency Access Card";
    if (s == ENT_CLUE_2)            return "Clue Digit 2";
    if (s == ENT_CLUE_7)            return "Clue Digit 7";
    if (s == ENT_CABINET_TRAIN_KEY) return "Cabinet / Train Key";
    if (s == ENT_CAT_CARRIER)       return "Cat Carrier";
    if (s == ENT_OBSERVATION_TOKEN) return "Observation Token";
    return "";
}

static void addEntity(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
                      int floor, int room, char symbol) {
    int n = entityCounts[floor - 1][room - 1];
    if (n >= MAX_ENTITIES_PER_ROOM) return;
    roomEntities[floor - 1][room - 1][n] = symbol;
    entityCounts[floor - 1][room - 1] = n + 1;
}

static void readEntityLine(const char* line, const int labelCol[ROOMS_PER_FLOOR], int floor,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int i = 0; line[i] != '\0'; i++) {
        char c = line[i];
        if (getEntityName(c)[0] == '\0') continue;
        for (int k = 0; k < ROOMS_PER_FLOOR; k++) {
            if (i >= labelCol[k] - 1 && i < labelCol[k] + 11) {
                addEntity(roomEntities, entityCounts, floor, k + 1, c);
                if (c == ENT_ENERGY_PACK)
                    addEntity(roomEntities, entityCounts, floor, k + 1, c);
            }
        }
    }
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    FILE* file = fopen(filename, "r");
    if (file == 0) return false;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int k = 0; k < ROOMS_PER_FLOOR - 1; k++) horizontalConn[f][k] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = ENT_NONE;
        }
    }

    char line[MAX_LINE_LEN];
    int labelCol[ROOMS_PER_FLOOR] = { 0 };
    int currentFloor = 0;
    int floorsSeen = 0;
    bool nextIsItemLine = false;

    while (fgets(line, MAX_LINE_LEN, file) != 0) {
        int len = 0;
        while (line[len] != '\0') len++;
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            len--;
            line[len] = '\0';
        }
        if (nextIsItemLine) {
            readEntityLine(line, labelCol, currentFloor, roomEntities, entityCounts);
            nextIsItemLine = false;
            continue;
        }

        int found = 0;
        int floorNum = 0;
        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] == 'F' && isDigitChar(line[i + 1]) && line[i + 2] == '-' &&
                line[i + 3] == 'R' && isDigitChar(line[i + 4])) {
                int f = line[i + 1] - '0';
                int r = line[i + 4] - '0';
                if (f >= 1 && f <= NUM_FLOORS && r >= 1 && r <= ROOMS_PER_FLOOR) {
                    labelCol[r - 1] = i;
                    floorNum = f;
                    found++;
                }
            }
        }
        if (found != ROOMS_PER_FLOOR) continue;

        for (int k = 0; k < ROOMS_PER_FLOOR - 1; k++) {
            char type = CONN_NONE;
            for (int j = labelCol[k] + 5; j < labelCol[k + 1]; j++) {
                if (line[j] != ' ') {
                    type = line[j];
                    if (type == CONN_LOCKED_DOOR && line[j + 1] == '1') type = CONN_NONE;
                    break;
                }
            }
            if (type != CONN_DOOR && type != CONN_WINDOW && type != CONN_LOCKED_DOOR &&
                type != CONN_SOLID_WALL)
                type = CONN_NONE;
            horizontalConn[floorNum - 1][k] = type;
        }
        currentFloor = floorNum;
        nextIsItemLine = true;
        floorsSeen++;
    }
    fclose(file);
    return floorsSeen == NUM_FLOORS;
}

static void setClues(const char* value, bool objectives[NUM_OBJECTIVES]) {
    for (int i = 0; value[i] != '\0'; i++) {
        if (value[i] == '4') objectives[OBJ_CLUE_4] = true;
        if (value[i] == '2') objectives[OBJ_CLUE_2] = true;
        if (value[i] == '7') objectives[OBJ_CLUE_7] = true;
    }
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    FILE* file = fopen(filename, "r");
    if (file == 0) return false;

    (void)playerFloor;
    (void)playerRoom;

    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = false;

    char line[MAX_LINE_LEN];
    while (fgets(line, MAX_LINE_LEN, file) != 0) {
        int len = 0;
        while (line[len] != '\0') len++;
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            len--;
            line[len] = '\0';
        }
        trimWhitespace(line);
        if (line[0] == '#') continue;
        int colon = -1;
        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] == ':') { colon = i; break; }
        }
        if (colon < 0) continue;
        line[colon] = '\0';
        char* key = line;
        char* value = line + colon + 1;
        trimWhitespace(key);
        trimWhitespace(value);
        for (int i = 0; key[i] != '\0'; i++) {
            if (key[i] >= 'a' && key[i] <= 'z') key[i] = (char)(key[i] - 'a' + 'A');
        }
        for (int i = 0; value[i] != '\0'; i++) {
            if (value[i] >= 'a' && value[i] <= 'z') value[i] = (char)(value[i] - 'a' + 'A');
        }
        bool yes = stringEquals(value, "YES");
        int number = 0;
        bool isNumber = value[0] != '\0';
        bool negative = false;
        int digitStart = 0;
        if (value[0] == '-') {
            negative = true;
            digitStart = 1;
            if (value[1] == '\0') isNumber = false;
        }
        for (int i = digitStart; isNumber && value[i] != '\0'; i++) {
            if (value[i] < '0' || value[i] > '9') isNumber = false;
            else number = number * 10 + (value[i] - '0');
        }
        if (!isNumber) number = 0;
        else if (negative) number = -number;

        if (stringEquals(key, "INITIAL_ENERGY") || stringEquals(key, "INITIAL_TIME") ||
            stringEquals(key, "INITIAL_SCORE")) {
            if (!isNumber) { fclose(file); return false; }
        }

        if (stringEquals(key, "INITIAL_ENERGY")) energy = clampInt(number, 0, MAX_ENERGY);
        else if (stringEquals(key, "INITIAL_TIME")) time = clampInt(number, 0, MAX_TIME);
        else if (stringEquals(key, "INITIAL_SCORE")) score = number;
        else if (stringEquals(key, "INITIAL_INVENTORY")) {
            if (!stringEquals(value, "NONE")) {
                for (int i = 0; value[i] != '\0'; i++) {
                    if (value[i] != ' ' && value[i] != ',') addItem(inventory, inventoryCount, value[i]);
                }
            }
        }
        else if (stringEquals(key, "CLUES_COLLECTED")) setClues(value, objectives);
        else if (stringEquals(key, "PASSENGER_RESCUED")) objectives[OBJ_PASSENGER_RESCUED] = yes;
        else if (stringEquals(key, "CAT_RESCUED")) objectives[OBJ_CAT_SECURED] = yes;
        else if (stringEquals(key, "CABINET_UNLOCKED")) objectives[OBJ_CABINET_UNLOCKED] = yes;
        else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) objectives[OBJ_TRAIN_KEY] = yes;
        else if (stringEquals(key, "FUSE_INSTALLED")) objectives[OBJ_FUSE_INSTALLED] = yes;
        else if (stringEquals(key, "LIFT_PASS_COLLECTED")) objectives[OBJ_LIFT_PASS] = yes;
        else if (stringEquals(key, "TRAIN_PREPARED")) objectives[OBJ_TRAIN_PREPARED] = yes;
    }
    fclose(file);
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS) return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) return false;
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char type;
            if (isDirectlyConnected(startFloor, startRoom, f, r, horizontalConn, type)) return true;
        }
    }
    return false;
}
