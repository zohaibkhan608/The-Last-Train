#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
using namespace std;

static const char* SAVE_FILE = "out/savegame.txt";
static const char* SUMMARY_FILE = "out/game_summary.txt";

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid room. Floors are 1-5 and rooms are 1-4."<<endl;
        return false;
    }

    char type;      
    bool connected = isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, type);
    if (!connected)
    {
        if (type == CONN_SOLID_WALL)
        {
            cout << "A solid wall blocks your way."<<endl;
        }
        else
        {
            cout << "There is no direct way from here to F" << targetFloor << "-R" << targetRoom <<endl;
        }
        return false;
    }

    bool allowed = canTraverse(targetFloor, targetRoom, type, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
    if (!allowed)
    {
        if (type == CONN_LOCKED_DOOR)
        {
            cout << "The door is locked. You need the Master Key."<<endl;
        }
        else
        {
            cout << "Lift 2 is offline. Install the Fuse and take the Lift Pass,"<<endl
                 << "or use the Emergency Access Card (3 trips)."<<endl;
        }
        return false;
    }

    
    if (type == CONN_WINDOW)
    {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    }
    else if (type == CONN_LIFT1 || type == CONN_LIFT2)
    {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
    }
    else
    {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }

    if (type == CONN_LIFT2 && !lift2Operational)
    {
        emergencyTripsLeft--;
        cout << "Emergency trip used. Trips left: " << emergencyTripsLeft <<endl;
    }

    
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You move to F" << currentFloor << "-R" << currentRoom << endl;
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You search the room carefully..."<<endl;
    if (entityCount == 0)
    {
        cout << "  Nothing here."<<endl;
    }

    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];
        cout << "  [" << symbol << "] " << getEntityName(symbol) << endl;

        int clueIndex = -1;
        if (symbol == ENT_CLUE_4)
        {
            clueIndex = OBJ_CLUE_4;
        }
        else if (symbol == ENT_CLUE_2)
        {
            clueIndex = OBJ_CLUE_2;
        }
        else if (symbol == ENT_CLUE_7)
        {
            clueIndex = OBJ_CLUE_7;
        }
        if (clueIndex != -1 && !objectives[clueIndex])
        {
            objectives[clueIndex] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "  You found a clue: digit " << symbol << "!  (+" << SCORE_CLUE_FOUND << " points)"<<endl;
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    
    bool itemInRoom = false;
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol)
        {
            itemInRoom = true;
        }
    }
    if (!itemInRoom)
    {
        cout << "There is no [" << itemSymbol << "] in this room."<<endl;
        return false;
    }
    if (itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7)
    {
        cout << getEntityName(itemSymbol) << " cannot be picked up. Try 'use' or 'inspect'."<<endl;
        return false;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is locked. Use: unlock <code>"<<endl;
        return false;
    }
    bool goesToInventory = true;
    if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT ||
        itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        goesToInventory = false;
    }
    if (goesToInventory && inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        cout << "Your inventory is full."<<endl;
        return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol)
        {
            for (int j = i; j < entityCount - 1; j++)
            {
                roomEntities[currentFloor - 1][currentRoom - 1][j] =
                    roomEntities[currentFloor - 1][currentRoom - 1][j + 1];
            }
            entityCount--;
            roomEntities[currentFloor - 1][currentRoom - 1][entityCount] = ENT_NONE;
            break;
        }
    }
    cout << "You take the " << getEntityName(itemSymbol) << "."<<endl;

    if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "  Energy +" << BONUS_ENERGY_PACK << endl;
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "  Energy +" << BONUS_EMERGENCY_TOOLKIT << endl;
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "  Time +" << BONUS_OBSERVATION_TOKEN << endl;
    }
    else
    {
        addItem(inventory, inventoryCount, itemSymbol);

        if (itemSymbol == ENT_MASTER_KEY)
        {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        }
        else if (itemSymbol == ENT_FUSE)
        {
            objectives[OBJ_FUSE_COLLECTED] = true;
        }
        else if (itemSymbol == ENT_LIFT_PASS)
        {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
        }
        else if (itemSymbol == ENT_CAT_CARRIER)
        {
            objectives[OBJ_CAT_CARRIER] = true;
        }
        else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
        {
            objectives[OBJ_TRAIN_KEY] = true;
            applyScoreDelta(score, SCORE_TRAIN_KEY);
        }
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You do not have [" << itemSymbol << "]."<<endl;
        return false;
    }
    
    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "The Control Panel is in F3-R4."<<endl;
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            return false;
        }
        cout << "You insert the Fuse. The Control Panel hums. (+" << SCORE_INSTALL_FUSE << ")"<<endl;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }
    
    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1 || objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "The injured passenger is in F4-R1."<<endl;
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout << "You treat the passenger. Passenger rescued! (+" << SCORE_RESCUE_PASSENGER << ")\n";
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3 || objectives[OBJ_CAT_SECURED])
        {
            cout << "The cat is in F3-R3."<<endl;
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout << "You gently put the cat in the carrier. Cat secured! (+" << SCORE_SECURE_CAT << ")"<<endl;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }
    
    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor != 5 || currentRoom != 2)
        {
            cout << "The train is at the Boarding Platform (F5-R2)."<<endl;
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED])
        {
            cout << "You cannot leave yet: rescue both the passenger and the cat first."<<endl;
            return false;
        }
        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        cout << "You start the train and everyone boards! (+"
             << (SCORE_PREPARE_TRAIN + SCORE_MISSION_VICTORY) << ")"<<endl;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }
    
    if (itemSymbol == ENT_MASTER_KEY)
    {
        cout << "The Master Key works automatically on the locked door (F3-R1 <-> F3-R2)."<<endl;
        return false;
    }
    
    cout << "You can't use that here."<<endl;
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    bool cabinetHere = false;
    if (currentFloor == 5 && currentRoom == 1)
    {
        for (int i = 0; i < entityCount; i++)
        {
            if (roomEntities[currentFloor - 1][currentRoom - 1][i] == ENT_CABINET_TRAIN_KEY)
            {
                cabinetHere = true;
            }
        }
    }
    if (!cabinetHere)
    {
        cout << "There is no cabinet here. It is in F5-R1."<<endl;
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is already open. Collect the Train Key with: collect ^"<<endl;
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        cout << "You don't know the whole code yet. Inspect rooms to find the 3 clue digits."<<endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives))
    {
        cout << "Wrong code. The cabinet stays shut."<<endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "Click! The cabinet opens. The Train Key is inside. (+" << SCORE_CABINET_UNLOCK << ")"<<endl;
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON])
    {
        return true;
    }
    return false;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    cout << "Rescue the passenger and the cat, open the cabinet, and board the train!" << endl;
    cout << "Type 'help' to see the commands." << endl;
    renderAsciiBuilding(0, 0);     
    cout << endl;

    bool startChosen = false;
    while (!startChosen)
    {
        char startText[MAX_LINE_LEN];
        cout << "Enter starting room (e.g. F4-R2 or 4 2), or 0 to load a saved game: ";
        cin.getline(startText, MAX_LINE_LEN);
        if (cin.fail())
        {
            if (cin.eof())
            {
                return;                 
            }
            cin.clear();               
            cin.ignore(10000, '\n');    
        }
        trimWhitespace(startText);

        int startFloor = 0;
        int startRoom = 0;

        bool startParsed = true;
        int startDigits[2];
        int startDigitCount = 0;
        for (int i = 0; startText[i] != '\0'; i++)
        {
            char c = startText[i];
            if (c >= '0' && c <= '9')
            {
                if (startDigitCount >= 2)
                {
                    startParsed = false;
                    break;
                }
                startDigits[startDigitCount] = c - '0';
                startDigitCount++;
            }
            else if (c != 'F' && c != 'f' && c != 'R' && c != 'r' && c != '-' && c != ' ' && c != '\t')
            {
                startParsed = false;
                break;
            }
        }
        if (startDigitCount != 2)
        {
            startParsed = false;
        }
        if (startParsed)
        {
            startFloor = startDigits[0];
            startRoom = startDigits[1];
        }

        if (stringEquals(startText, "0"))
        {
            bool loaded = loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,    roomEntities, entityCounts);
            if (loaded)
            {
                cout << "Saved game loaded." << endl;
                startChosen = true;
            }
            else
            {
                cout << "No valid saved game found." << endl;
            }
        }
        else if (!startParsed)
        {
            cout << "I did not understand that. Examples: F4-R2   4 2   42" << endl;
        }
        else if (validateStartingRoom(startFloor, startRoom, horizontalConn))
        {
            playerFloor = startFloor;
            playerRoom = startRoom;
            startChosen = true;
        }
        else
        {
            cout << "That is not a valid starting room." << endl;
        }
    }
    
    bool playerQuit = false;
    while (true)
    {
       
       renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);

        char lineText[MAX_LINE_LEN];
        cout << "> ";
        cin.getline(lineText, MAX_LINE_LEN);
        if (cin.fail())
        {
            if (cin.eof())
            {
                playerQuit = true;      
                break;
            }
            cin.clear();               
            cin.ignore(10000, '\n');    
        }
        trimWhitespace(lineText);

        char command[MAX_LINE_LEN];
        char argument[MAX_LINE_LEN];
        int pos = 0;                    
        int n = 0;                      
        while (lineText[pos] != '\0' && lineText[pos] != ' ')
        {
            command[n] = lineText[pos];
            n++;
            pos++;
        }
        command[n] = '\0';
        while (lineText[pos] == ' ')
        {
            pos++;                      
        }
        n = 0;
        while (lineText[pos] != '\0')
        {
            argument[n] = lineText[pos];    
            n++;
            pos++;
        }
        argument[n] = '\0';

        for (int i = 0; command[i] != '\0'; i++)
        {
            if (command[i] >= 'A' && command[i] <= 'Z')
            {
                command[i] = (char)(command[i] - 'A' + 'a');
            }
        }

        if (command[0] == '\0')
        {
            continue;                 
        }

        int itemsInRoom = entityCounts[playerFloor - 1][playerRoom - 1];

        
        bool lift2Works = false;
        if (objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS))
        {
            lift2Works = true;
        }

        if (stringEquals(command, "move"))
        {
            int moveFloor = 0;
            int moveRoom = 0;
            bool moveParsed = true;
            int moveDigits[2];
            int moveDigitCount = 0;
            for (int i = 0; argument[i] != '\0'; i++)
            {
                char c = argument[i];
                if (c >= '0' && c <= '9')
                {
                    if (moveDigitCount >= 2)
                    {
                        moveParsed = false;
                        break;
                    }
                    moveDigits[moveDigitCount] = c - '0';
                    moveDigitCount++;
                }
                else if (c != 'F' && c != 'f' && c != 'R' && c != 'r' && c != '-' && c != ' ' && c != '\t')
                {
                    moveParsed = false;
                    break;
                }
            }
            if (moveDigitCount != 2)
            {
                moveParsed = false;
            }
            if (moveParsed)
            {
                moveFloor = moveDigits[0];
                moveRoom = moveDigits[1];
            }
            if (moveParsed)
            {
                handleMoveCommand(moveFloor, moveRoom, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Works);
            }
            else
            {
                cout << "Usage: move <room>   e.g. move F2-R3   or   move 2 3" << endl;
            }
        }
        else if (stringEquals(command, "inspect"))
        {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, itemsInRoom, objectives, score);
        }
        else if (stringEquals(command, "collect"))
        {
            
            if (argument[0] == '\0' || argument[1] != '\0')
            {
                cout << "Usage: collect <symbol>   e.g. collect <" << endl;
            }
            else
            {
                char item = argument[0];
                bool collected = handleCollectCommand(item, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],  inventory, inventoryCount, objectives);
                if (collected && item == ENT_EMERGENCY_CARD)
                {
                    emergencyTripsLeft = 3;
                    cout << "  You can make 3 emergency trips on Lift 2." << endl;
                }
            }
        }
        else if (stringEquals(command, "use"))
        {
            if (argument[0] == '\0' || argument[1] != '\0')
            {
                cout << "Usage: use <symbol>   e.g. use *" << endl;
            }
            else
            {
                handleUseCommand(argument[0], playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
            }
        }
        else if (stringEquals(command, "unlock"))
        {
            if (argument[0] == '\0')
            {
                cout << "Usage: unlock <code>" << endl;
            }
            else
            {
                bool opened = handleUnlockCabinetCommand(argument, playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
                if (opened)
                {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }
        }
        else if (stringEquals(command, "map"))
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (stringEquals(command, "objectives"))
        {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "help"))
        {
            cout << "\nCOMMANDS"<<endl;
            cout << "  move <room>           e.g. move F2-R3   or   move 2 3   or   move 23"<<endl;
            cout << "  inspect               search the room (reveals clue digits)"<<endl;
            cout << "  collect <symbol>      e.g. collect <    (symbol is shown in [ ])"<<endl;
            cout << "  use <symbol>          e.g. use *"<<endl;
            cout << "  unlock <code>         open the cabinet in F5-R1"<<endl;
            cout << "  map | objectives | help"<<endl;
            cout << "  save | load           save / load out/savegame.txt"<<endl;
            cout << "  quit                  save, write summary and exit"<<endl;
        }
        else if (stringEquals(command, "save"))
        {
            bool saved = saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft,
                      roomEntities, entityCounts);
            if (saved)
            {
                cout << "Game saved to " << SAVE_FILE << endl;
            }
            else
            {
                cout << "Could not write " << SAVE_FILE << " (does the out/ folder exist?)" << endl;
            }
        }
        else if (stringEquals(command, "load"))
        {
            bool loaded = loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,
                         roomEntities, entityCounts);
            if (loaded)
            {
                cout << "Game loaded." << endl;
            }
            else
            {
                cout << "No valid saved game found." << endl;
            }
        }
        else if (stringEquals(command, "quit"))
        {
            playerQuit = true;
            break;
        }
        else
        {
            cout << "Unknown command. Type 'help'." << endl;
        }

        objectives[OBJ_LIFT2_ACTIVE] = false;
        if (objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS))
        {
            objectives[OBJ_LIFT2_ACTIVE] = true;
        }

        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            for (int i = 0; i < entityCounts[3][0]; i++)
            {
                if (roomEntities[3][0][i] == ENT_PASSENGER)
                {
                    for (int j = i; j < entityCounts[3][0] - 1; j++)
                    {
                        roomEntities[3][0][j] = roomEntities[3][0][j + 1];
                    }
                    entityCounts[3][0]--;
                    roomEntities[3][0][entityCounts[3][0]] = ENT_NONE;
                    break;
                }
            }
        }

        if (objectives[OBJ_CAT_SECURED])
        {
            for (int i = 0; i < entityCounts[2][2]; i++)
            {
                if (roomEntities[2][2][i] == ENT_CAT)
                {
                    for (int j = i; j < entityCounts[2][2] - 1; j++)
                    {
                        roomEntities[2][2][j] = roomEntities[2][2][j + 1];
                    }
                    entityCounts[2][2]--;
                    roomEntities[2][2][entityCounts[2][2]] = ENT_NONE;
                    break;
                }
            }
        }

        if (checkEndConditions(energy, time, objectives))
        {
            break;
        }
    }

    bool victory = objectives[OBJ_MISSION_WON];
    if (!playerQuit && !victory)
    {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    if (victory)
    {
        printHeader("MISSION COMPLETE");
    }
    else if (playerQuit)
    {
        printHeader("SESSION ENDED");
    }
    else
    {
        printHeader("MISSION FAILED");
        if (energy <= 0)
        {
            cout << "You ran out of Energy." << endl;
        }
        else
        {
            cout << "You ran out of Time." << endl;
        }
    }

    renderObjectivesChecklist(objectives);
    cout << "\nFinal score: " << score << " / 520" << endl;

    saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);
    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
    cout << "Saved " << SAVE_FILE << " and " << SUMMARY_FILE << endl;
}
