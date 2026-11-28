// battle.h — battle rules: movement, combat, group orders, the Roman AI, casualty pop-ups.
//
// Every order works in two steps:
//   1. Plan: units get their new cell at once (they then glide there on screen)
//      and are marked "wantsAttack".
//   2. Once every unit has arrived: ResolveAttacks() — each marked unit attacks
//      an enemy in range.
#ifndef BATTLE_H
#define BATTLE_H

#include "grid.h"
#include "unit.h"

// Distance in cells when diagonal steps are allowed (8 directions).
int Distance(Cell a, Cell b);

// Mark the cells unit k can move to this turn. River, mountains and enemies block;
// friendly units never block: a unit can pass through them, and if it stops on a
// friend of another group, the two swap places.
void ComputeReachable(int k, bool reach[GRID_ROWS][GRID_COLS]);

// Mark every cell that at least one unit of group g can reach this turn
// (shown as the group's range when it is selected).
void ComputeGroupRange(GroupId g, bool range[GRID_ROWS][GRID_COLS]);

// Can `attacker` attack `target` right now? (adjacent, or 2 cells away for ranged units)
bool CanAttack(int attacker, int target);

// Resolve one attack (losses, strike-back, pop-ups).
void Attack(int attacker, int target);

// ---------------------------------------------------------------- group orders

typedef enum {
    ORDER_ADVANCE,   // march straight toward the enemy's side of the field
    ORDER_HOLD,      // stay in place, fight whatever is in range
    ORDER_CHARGE,    // each unit runs at the nearest enemy
    ORDER_COUNT
} Order;

const char *OrderName(Order o);
const char *OrderHelp(Order o);

// Returns how many units actually changed cell.
int GiveOrder(GroupId g, Order o);

// Move the whole group so that its centre goes to `destination`, keeping its shape
// (each unit goes as far as it can this turn).
void MoveGroupTo(GroupId g, Cell destination);

// Every unit of the group marches toward one enemy unit.
void ChargeEnemy(GroupId g, int enemy);

// The cell in the middle of a group's living units.
Cell GroupCentre(GroupId g);

// The Roman AI: every Roman unit marches toward the nearest enemy.
void PlanRomanTurn(void);

// Mark every living unit of group g to fight whatever is in range (used for "Hold").
void HoldGroup(GroupId g);

// Every unit marked "wantsAttack" attacks an enemy in range (the weakest one).
void ResolveAttacks(void);

// ---------------------------------------------------------------- combat effects

// Casualty pop-up: "-183" rising above a unit that lost men.
typedef struct {
    Vector2 pos;
    int men;
    float age;     // seconds since it appeared (negative = not shown yet)
} Popup;

// Arrow flying from an archer to its target.
typedef struct {
    Vector2 from;
    Vector2 to;
    float age;     // seconds since it was shot
} Arrow;

#define MAX_POPUPS  256
#define POPUP_LIFE  1.6f
#define MAX_ARROWS  128
#define ARROW_FLIGHT 0.45f   // seconds an arrow takes to reach its target

extern Popup popups[MAX_POPUPS];
extern int popupCount;
extern Arrow arrows[MAX_ARROWS];
extern int arrowCount;

void UpdateEffects(float dt);   // age pop-ups and arrows, remove finished ones
void ClearEffects(void);

#endif
