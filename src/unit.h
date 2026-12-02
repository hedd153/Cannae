// unit.h — unit classes, groups, and the list of units on the map.
#ifndef UNIT_H
#define UNIT_H

#include "raylib.h"
#include "grid.h"
#include <stdbool.h>

typedef enum {
    SIDE_CARTHAGE,
    SIDE_ROME
} Side;

// Three classes, each drawn with its own shape.
typedef enum {
    CLASS_INFANTRY,   // circle
    CLASS_CAVALRY,    // square
    CLASS_ARCHER,     // triangle (slingers, javelin men: anyone who can shoot)
    CLASS_COUNT
} UnitClass;

#define RANGED_RANGE 4   // how far ranged units shoot, in cells (was 2)

// Stats shared by every unit of one class on one side (see the table in unit.c).
typedef struct {
    const char *name;
    int men;          // starting strength
    int attack;
    int defense;
    int move;         // cells per turn
    bool ranged;      // can also attack up to RANGED_RANGE cells away
} ClassStats;

extern const ClassStats CLASS_STATS[2][CLASS_COUNT];   // [side][class]

// Groups: the player gives orders to a whole group, not to single units.
typedef enum {
    // Hannibal's army (the player)
    GROUP_LEFT_CAVALRY,
    GROUP_LEFT_AFRICANS,
    GROUP_CENTRE,
    GROUP_RIGHT_AFRICANS,
    GROUP_RIGHT_CAVALRY,
    GROUP_SKIRMISHERS,
    // The Roman army (the computer)
    GROUP_VELITES,
    GROUP_LEGIONS,
    GROUP_ROMAN_CAVALRY,
    GROUP_ALLIED_CAVALRY,
    GROUP_COUNT
} GroupId;

#define CARTHAGE_GROUP_COUNT 6   // groups 0..5 belong to Hannibal

typedef struct {
    const char *name;      // e.g. "Left wing cavalry"
    const char *troops;    // who the men are, e.g. "Numidian cavalry"
    Side side;
    UnitClass unitClass;
} GroupInfo;

extern const GroupInfo GROUPS[GROUP_COUNT];

// One unit on the map.
typedef struct {
    GroupId group;
    Side side;
    UnitClass unitClass;
    int men;          // men left (0 = destroyed: drawn black)
    int startMen;
    Cell cell;        // where the unit is on the grid
    Vector2 pos;      // where it is drawn: glides toward the centre of its cell
    float spawnTime;  // when it leaves the camp during deployment (seconds)
    bool visible;     // false while it is still waiting in the camp
    bool attacked;    // already attacked this turn
    bool wantsAttack; // will attack an enemy in range once everyone has moved
} Unit;

#define MAX_UNITS 200

extern Unit units[MAX_UNITS];
extern int unitCount;

void ClearUnits(void);

// Add a unit of `group` that starts at `start` (a camp) and marches to `target`.
int AddUnit(GroupId group, Cell target, Vector2 start, float spawnTime);

bool IsAlive(const Unit *u);
const ClassStats *StatsOf(const Unit *u);

// Index of the living unit on this cell, or -1.
int UnitAtCell(Cell c);

// Make units leave the camp when their time comes and glide toward their cell.
void UpdateUnitMovement(float time, float dt);

// True when every unit is visible and standing on its cell.
bool AllUnitsSettled(void);

// Put every unit on its cell at once (skip the march).
void SnapAllUnits(void);

int TotalMen(Side side);   // men still alive
int StartMen(Side side);   // men at the start of the battle

int GroupUnitsAlive(GroupId g);
int GroupMen(GroupId g);

#endif
