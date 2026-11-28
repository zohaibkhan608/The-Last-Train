#include "level.h"
#include "util.h"

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdio>
#include <cstdlib>

using namespace std;


// 1. Get the name of an entity
const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
        case ENT_MASTER_KEY:
            return "Master Key";

        case ENT_ENERGY_PACK:
            return "Energy Pack";

        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";

        case ENT_CLUE_4:
            return "Clue Digit 4";

        case ENT_FUSE:
            return "Fuse";

        case ENT_CAT:
            return "Cat";

        case ENT_CONTROL_PANEL:
            return "Control Panel";

        case ENT_LIFT_PASS:
            return "Lift Pass";

        case ENT_PASSENGER:
            return "Injured Passenger";

        case ENT_MEDICAL_KIT:
            return "Medical Kit";

        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";

        case ENT_CLUE_2:
            return "Clue Digit 2";

        case ENT_CLUE_7:
            return "Clue Digit 7";

        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet";

        case ENT_CAT_CARRIER:
            return "Cat Carrier";

        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";

        default:
            return "Unknown Item";
    }
}


// 2. Check whether a character is an entity
bool isEntitySymbol(char symbol)
{
    switch (symbol)
    {
        case ENT_MASTER_KEY:
        case ENT_ENERGY_PACK:
        case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4:
        case ENT_FUSE:
        case ENT_CAT:
        case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS:
        case ENT_PASSENGER:
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
        case ENT_CLUE_2:
        case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY:
        case ENT_CAT_CARRIER:
        case ENT_OBSERVATION_TOKEN:
            return true;

        default:
            return false;
    }
}


// 3. Load the original building map
bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);

    if (!file)
    {
        cout << "Error opening building file" << endl;
        return false;
    }

    // Initialize all arrays
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            entityCounts[i][j] = 0;

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
            {
                roomEntities[i][j][k] = ENT_NONE;
            }

            if (j < ROOMS_PER_FLOOR - 1)
            {
                horizontalConn[i][j] = CONN_NONE;
            }
        }
    }

    char line[MAX_LINE_LEN];
    char entityLine[MAX_LINE_LEN];

    bool floorFound[NUM_FLOORS] = {false};

    // Read the building file line by line
    while (file.getline(line, MAX_LINE_LEN))
    {
        for (int f = 0; f < NUM_FLOORS; f++)
        {
            char labels[ROOMS_PER_FLOOR][8];
            const char* roomPos[ROOMS_PER_FLOOR];

            // Create and find room labels
            for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            {
                snprintf(labels[r], sizeof(labels[r]),
                         "F%d-R%d", f + 1, r + 1);

                roomPos[r] = strstr(line, labels[r]);
            }

            // Check whether this floor exists in this line
            if (roomPos[0] == nullptr)
            {
                continue;
            }

            // Make sure all four room labels exist
            for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            {
                if (roomPos[r] == nullptr)
                {
                    file.close();
                    return false;
                }
            }

            // Prevent duplicate floor entries
            if (floorFound[f])
            {
                file.close();
                return false;
            }

            floorFound[f] = true;

            // Read the entity line below the room labels
            if (!file.getline(entityLine, MAX_LINE_LEN))
            {
                file.close();
                return false;
            }

            // Read horizontal connections
            for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
            {
                const char* start = roomPos[r] + 5;
                const char* end = roomPos[r + 1];

                for (const char* p = start; p < end; p++)
                {
                    if (*p == CONN_DOOR ||
                        *p == CONN_WINDOW ||
                        *p == CONN_SOLID_WALL)
                    {
                        horizontalConn[f][r] = *p;
                        break;
                    }

                    if (*p == CONN_LOCKED_DOOR)
                    {
                        const char* q = p + 1;

                        // Skip spaces after L
                        while (q < end && *q == ' ')
                        {
                            q++;
                        }

                        // L1 is stored as character '1'
                        if (q < end && *q == '1')
                        {
                            horizontalConn[f][r] = '1';
                        }
                        else
                        {
                            horizontalConn[f][r] = CONN_LOCKED_DOOR;
                        }

                        break;
                    }
                }
            }

            // Read entities in each room
            int lineLength = static_cast<int>(strlen(entityLine));

            for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            {
                int start = static_cast<int>(roomPos[r] - line) - 1;

                int end;

                if (r < ROOMS_PER_FLOOR - 1)
                {
                    end = static_cast<int>(roomPos[r + 1] - line) - 1;
                }
                else
                {
                    end = lineLength;
                }

                // Check array boundaries
                if (start < 0)
                {
                    start = 0;
                }

                if (end > lineLength)
                {
                    end = lineLength;
                }

                int count = 0;

                for (int x = start; x < end; x++)
                {
                    if (isEntitySymbol(entityLine[x]))
                    {
                        if (count >= MAX_ENTITIES_PER_ROOM)
                        {
                            file.close();
                            return false;
                        }

                        roomEntities[f][r][count] = entityLine[x];
                        count++;
                    }
                }

                entityCounts[f][r] = count;
            }
        }
    }

    // Check that all five floors were found
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        if (!floorFound[i])
        {
            file.close();
            return false;
        }
    }

    file.close();

    return true;
}


// 4. Load the initial game state
bool loadInitialState(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft)
{
    ifstream file(filename);

    if (!file)
    {
        cout << "Error opening initial state file" << endl;
        return false;
    }

    // Set starting values
    playerFloor = 1;
    playerRoom = 1;

    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;

    inventoryCount = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = '\0';
    }

    // Set all objectives to false
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    emergencyTripsLeft = 3;

    char line[MAX_LINE_LEN];

    // Read initial state file
    while (file.getline(line, MAX_LINE_LEN))
    {
        sscanf(line, "INITIAL_ENERGY: %d", &energy);
        sscanf(line, "INITIAL_TIME: %d", &time);
        sscanf(line, "INITIAL_SCORE: %d", &score);

        if (strncmp(line, "PASSENGER_RESCUED:", 18) == 0)
        {
            objectives[OBJ_PASSENGER_RESCUED] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "CAT_RESCUED:", 12) == 0)
        {
            objectives[OBJ_CAT_SECURED] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "CABINET_UNLOCKED:", 17) == 0)
        {
            objectives[OBJ_CABINET_UNLOCKED] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "TRAIN_KEY_COLLECTED:", 20) == 0)
        {
            objectives[OBJ_TRAIN_KEY] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "FUSE_INSTALLED:", 14) == 0)
        {
            objectives[OBJ_FUSE_INSTALLED] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "LIFT_PASS_COLLECTED:", 20) == 0)
        {
            objectives[OBJ_LIFT_PASS] =
                (strstr(line, "YES") != nullptr);
        }

        if (strncmp(line, "TRAIN_PREPARED:", 15) == 0)
        {
            objectives[OBJ_TRAIN_PREPARED] =
                (strstr(line, "YES") != nullptr);
        }
    }

    file.close();

    return true;
}


// 5. Validate the starting room
bool validateStartingRoom(
    int startFloor,
    int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // Check floor number
    if (startFloor < 1 || startFloor > NUM_FLOORS)
    {
        return false;
    }

    // Check room number
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    // Horizontal connections are not needed for checking
    // whether the floor and room numbers are valid.
    (void)horizontalConn;

    return true;
}
