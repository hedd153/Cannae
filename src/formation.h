// formation.h — where each unit stands when an army is deployed.
#ifndef FORMATION_H
#define FORMATION_H

#include "grid.h"
#include "unit.h"

typedef enum {
    FORMATION_STRAIGHT,
    FORMATION_CRESCENT,
    FORMATION_COUNT
} Formation;

typedef enum {
    DIFFICULTY_HISTORICAL,   // Rome as at Cannae: 95 units, 86,000 men
    DIFFICULTY_FUN,          // Rome about as strong as Hannibal: 57 units, 51,200 men
    DIFFICULTY_COUNT
} Difficulty;

const char *DifficultyName(Difficulty d);
const char *DifficultyDescription(Difficulty d);

// One place in a formation: which group's unit stands on which cell.
typedef struct {
    GroupId group;
    Cell cell;
} Slot;

#define MAX_SLOTS 128

const char *FormationName(Formation f);
const char *FormationDescription(Formation f);

// Fill `slots` with Hannibal's army in formation f. Returns the number of slots.
int CarthageFormation(Formation f, Slot slots[]);

// Fill `slots` with the Roman deployment (smaller in Fun mode). Returns the number of slots.
int RomanFormation(Slot slots[], Difficulty d);

// Print a warning for every slot on an impassable cell or on a cell used twice.
void CheckFormation(const char *name, const Slot slots[], int count);

#endif
