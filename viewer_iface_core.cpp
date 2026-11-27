#include "viewer_iface.h"
#include "level.h"
#include <iostream>
#include <fstream>
using namespace std;

static const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] =
{
    { "Entrance Lobby", "Reception", "Waiting Area", "Utility Room" },
    { "Lounge", "Archive", "Lab", "Meeting Room" },
    { "Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room" },
    { "First Aid Station", "Medical Room", "Maintenance Corridor", "Office" },
    { "Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck" }
};

static const char* objectiveNames[NUM_OBJECTIVES] =
{
    "Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found",
    "Cabinet unlocked (427)", "Train Key acquired", "Fuse collected", "Fuse installed",
    "Lift Pass collected", "Lift 2 operational", "Passenger rescued", "Cat Carrier collected",
    "Cat secured", "Train prepared and boarded", "Mission won", "Mission failed"
};

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    int energyFilled = (energy * 20) / MAX_ENERGY;
    int timeFilled = (time * 20) / MAX_TIME;

    cout << endl << "------------------------------------------------" << endl;
    cout << "Location : F" << playerFloor << "-R" << playerRoom << " ("
         << roomNames[playerFloor - 1][playerRoom - 1] << ")" << endl;

    cout << "Energy   : [";
    for (int i = 0; i < 20; i++)
    {
        if (i < energyFilled)
        {
            cout << '#';
        }
        else
        {
            cout << '.';
        }
    }
    cout << "] " << energy << "/" << MAX_ENERGY << endl;

    cout << "Time     : [";
    for (int i = 0; i < 20; i++)
    {
        if (i < timeFilled)
        {
            cout << '#';
        }
        else
        {
            cout << '.';
        }
    }
    cout << "] " << time << "/" << MAX_TIME << endl;

    cout << "Score    : " << score << " / 520" << endl;
    cout << "Inventory: ";
    if (inventoryCount == 0)
    {
        cout << "(empty)";
    }
    for (int i = 0; i < inventoryCount; i++)
    {
        cout << "[" << inventory[i] << "] " << getEntityName(inventory[i]) << "  ";
    }
    cout << endl << "Lift 2 emergency trips left: " << emergencyTripsLeft << endl;
    cout << "------------------------------------------------" << endl;
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout << "You are in " << roomNames[floor - 1][room - 1] << "." << endl;
    cout << "You can see: ";
    int shown = 0;
    for (int i = 0; i < entityCount; i++)
    {
        char c = roomEntities[floor - 1][room - 1][i];
        if (c == ENT_CLUE_4 || c == ENT_CLUE_2 || c == ENT_CLUE_7)
        {
            continue;
        }
        cout << "[" << c << "] " << getEntityName(c) << "  ";
        shown++;
    }
    if (shown == 0)
    {
        cout << "nothing special";
    }
    cout << endl;
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    ifstream file("data/building.txt");
    if (!file)
    {
        cout << "(cannot open data/building.txt)" << endl;
        return;
    }
    cout << endl << "  BUILDING MAP  (<YOU> = your room)" << endl << endl;

    char line[MAX_LINE_LEN];
    bool skipNext = false;
    while (file.getline(line, MAX_LINE_LEN))
    {
        int len = 0;
        while (line[len] != '\0')
        {
            len++;
        }
        if (len > 0 && line[len - 1] == '\r')
        {
            line[len - 1] = '\0';
        }

        if (skipNext)
        {
            skipNext = false;
            continue;
        }
        if (line[0] == 'O' && line[1] == 'B' && line[2] == 'J' && line[3] == 'E' &&
            line[4] == 'C' && line[5] == 'T' && line[6] == 'S')
        {
            break;
        }

        int labels = 0;
        for (int i = 0; line[i] != '\0'; i++)
        {
            if (line[i] == 'F' && line[i + 1] >= '0' && line[i + 1] <= '9' && line[i + 2] == '-' &&
                line[i + 3] == 'R' && line[i + 4] >= '0' && line[i + 4] <= '9')
            {
                labels++;
            }
        }
        if (labels == ROOMS_PER_FLOOR)
        {
            skipNext = true;
            for (int i = 0; line[i] != '\0'; i++)
            {
                if (line[i] == 'F' && line[i + 1] - '0' == playerFloor && line[i + 2] == '-' &&
                    line[i + 3] == 'R' && line[i + 4] - '0' == playerRoom)
                {
                    line[i] = '<';
                    line[i + 1] = 'Y';
                    line[i + 2] = 'O';
                    line[i + 3] = 'U';
                    line[i + 4] = '>';
                }
            }
        }
        cout << line << endl;
    }
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout << endl << "OBJECTIVES" << endl;
    for (int i = 0; i < OBJ_MISSION_WON; i++)
    {
        if (objectives[i])
        {
            cout << "  [X] " << objectiveNames[i] << endl;
        }
        else
        {
            cout << "  [ ] " << objectiveNames[i] << endl;
        }
    }
}
