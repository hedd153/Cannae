// formation.h — where each unit stands when an army is deployed.
#ifndef FORMATION_H
#define FORMATION_H

#include "grid.h"
#include "unit.h"

typedef enum {
    FORMATION_STRAIGHT,
    FORMATION_CRESCENT,
    FORMATION_CUSTOM,     // the player places one block per group
    FORMATION_COUNT
} Formation;

// One place in a formation: which group's unit stands on which cell.
typedef struct {
    GroupId group;
    Cell cell;
} Slot;

#define MAX_SLOTS 128

const char *FormationName(Formation f);
const char *FormationDescription(Formation f);

// Fill `slots` with Hannibal's army in formation f (straight or crescent;
// a custom formation is built by the player). Returns the number of slots.
int CarthageFormation(Formation f, Slot slots[]);

// The Roman army's formation, chosen by the player before the battle.
typedef enum {
    ROME_BLOCK,     // the historical deep block
    ROME_WEDGE,     // a spearhead aimed at Hannibal's centre
    ROME_FORMATION_COUNT
} RomanPlan;

const char *RomanFormationName(RomanPlan p);
const char *RomanFormationDescription(RomanPlan p);

// Fill `slots` with the Roman deployment. Returns the number of slots.
int RomanFormation(RomanPlan p, Slot slots[]);

// ---------------------------------------------------------------- custom formation

// Where the player may place blocks: a band on Hannibal's side of the field.
#define DEPLOY_TOP     16
#define DEPLOY_BOTTOM  25
#define DEPLOY_LEFT    10
#define DEPLOY_RIGHT   36

bool InDeployZone(Cell c);

#define MAX_BLOCK_CELLS 20

// The cells of group g's block, turned `rotation` quarter turns clockwise,
// centred on `centre`. Returns how many cells (= the group's number of units).
int BlockCells(GroupId g, int rotation, Cell centre, Cell cells[]);

// Print a warning for every slot on an impassable cell or on a cell used twice.
void CheckFormation(const char *name, const Slot slots[], int count);

#endif
