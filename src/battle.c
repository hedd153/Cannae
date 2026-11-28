// battle.c — battle rules: movement, combat, group orders, the Roman AI, casualty pop-ups.
#include "battle.h"
#include <stdlib.h>

#define COMBAT_K      100.0f   // k in the combat formula (men)
#define RANGED_FACTOR 0.75f    // ranged attacks do 75% of melee damage

// The 8 directions: (di, dj) pairs.
static const int DIR_I[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
static const int DIR_J[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

Popup popups[MAX_POPUPS];
int popupCount = 0;
Arrow arrows[MAX_ARROWS];
int arrowCount = 0;

// ================================================================ distances

int Distance(Cell a, Cell b)
{
    int di = abs(a.i - b.i);
    int dj = abs(a.j - b.j);
    return (di > dj) ? di : dj;
}

// Squared straight-line distance: used to pick the cell closest to a goal.
static int DistanceSquared(Cell a, Cell b)
{
    int di = a.i - b.i;
    int dj = a.j - b.j;
    return di * di + dj * dj;
}

static int NearestEnemy(int k)
{
    int best = -1;
    for (int e = 0; e < unitCount; e++) {
        if (!IsAlive(&units[e]) || units[e].side == units[k].side)
            continue;
        if (best < 0 || DistanceSquared(units[k].cell, units[e].cell) <
                        DistanceSquared(units[k].cell, units[best].cell))
            best = e;
    }
    return best;
}

// ================================================================ movement

// Breadth-first search from unit k: steps[j][i] = number of steps to reach cell (i, j)
// within its movement, -1 = out of range. Enemies block the way, friends don't.
static void Explore(int k, int steps[GRID_ROWS][GRID_COLS])
{
    static Cell queue[GRID_ROWS * GRID_COLS];
    int head = 0, tail = 0;

    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++)
            steps[j][i] = -1;

    Unit *u = &units[k];
    int move = StatsOf(u)->move;
    steps[u->cell.j][u->cell.i] = 0;
    queue[tail++] = u->cell;

    while (head < tail) {
        Cell c = queue[head++];
        if (steps[c.j][c.i] == move)
            continue;   // no movement left from here

        for (int d = 0; d < 8; d++) {
            Cell next = { c.i + DIR_I[d], c.j + DIR_J[d] };
            if (!IsPassable(next) || steps[next.j][next.i] != -1)
                continue;

            int other = UnitAtCell(next);
            if (other >= 0 && units[other].side != u->side)
                continue;   // enemies block the way

            steps[next.j][next.i] = steps[c.j][c.i] + 1;
            queue[tail++] = next;
        }
    }
}

void ComputeReachable(int k, bool reach[GRID_ROWS][GRID_COLS])
{
    static int steps[GRID_ROWS][GRID_COLS];
    Explore(k, steps);

    // A unit can stop on an empty cell, or on a cell held by a friend of another
    // group (they swap places, see MoveUnitToward). Not on its own group's units:
    // those move in order, front first, to make room.
    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++) {
            reach[j][i] = false;
            if (steps[j][i] <= 0)
                continue;
            int other = UnitAtCell((Cell){ i, j });
            reach[j][i] = (other < 0) || (units[other].group != units[k].group);
        }
}

void ComputeGroupRange(GroupId g, bool range[GRID_ROWS][GRID_COLS])
{
    static int steps[GRID_ROWS][GRID_COLS];

    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++)
            range[j][i] = false;

    // Every cell that at least one unit of the group can reach this turn.
    for (int k = 0; k < unitCount; k++) {
        if (units[k].group != g || !IsAlive(&units[k]))
            continue;
        Explore(k, steps);
        for (int j = 0; j < GRID_ROWS; j++)
            for (int i = 0; i < GRID_COLS; i++)
                if (steps[j][i] >= 0)
                    range[j][i] = true;
    }
}

// A friend on cell `from` must make room: it steps to a free neighbouring cell,
// the one closest to `fallback` (where the incoming unit came from). If every
// neighbour is taken, it simply takes `fallback` (the two units swap).
// Call this after the incoming unit has been put on `from`.
static Cell StepAsideCell(Cell from, Cell fallback)
{
    Cell best = fallback;
    bool found = false;
    for (int d = 0; d < 8; d++) {
        Cell c = { from.i + DIR_I[d], from.j + DIR_J[d] };
        if (!IsPassable(c) || UnitAtCell(c) >= 0)
            continue;
        if (!found || DistanceSquared(c, fallback) < DistanceSquared(best, fallback)) {
            best = c;
            found = true;
        }
    }
    return best;
}

// Move unit k to the reachable cell closest to `goal` (if that gets it closer).
// Returns true if the unit changed cell.
static bool MoveUnitToward(int k, Cell goal)
{
    static bool reach[GRID_ROWS][GRID_COLS];
    ComputeReachable(k, reach);

    Cell best = units[k].cell;
    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++) {
            Cell c = { i, j };
            if (reach[j][i] && DistanceSquared(c, goal) < DistanceSquared(best, goal))
                best = c;
        }

    bool moved = (best.i != units[k].cell.i || best.j != units[k].cell.j);
    if (moved) {
        int friendUnit = UnitAtCell(best);
        Cell oldCell = units[k].cell;
        units[k].cell = best;
        if (friendUnit >= 0)
            units[friendUnit].cell = StepAsideCell(best, oldCell);
    }
    return moved;
}

// ================================================================ combat

bool CanAttack(int attacker, int target)
{
    Unit *a = &units[attacker];
    Unit *t = &units[target];
    if (!IsAlive(a) || !IsAlive(t) || a->side == t->side || a->attacked)
        return false;

    int d = Distance(a->cell, t->cell);
    return d == 1 || (d == 2 && StatsOf(a)->ranged);
}

// Is there an enemy unit k could attack from where it stands?
static bool EnemyInRange(int k)
{
    for (int e = 0; e < unitCount; e++) {
        if (!IsAlive(&units[e]) || units[e].side == units[k].side)
            continue;
        int d = Distance(units[k].cell, units[e].cell);
        if (d == 1 || (d == 2 && StatsOf(&units[k])->ranged))
            return true;
    }
    return false;
}

// Surround bonus: n = units of the attacking side next to the target (attacker included).
static float SurroundBonus(int target, Side attackers)
{
    int n = 0;
    for (int k = 0; k < unitCount; k++) {
        if (IsAlive(&units[k]) && units[k].side == attackers &&
            Distance(units[k].cell, units[target].cell) == 1)
            n++;
    }
    if (n >= 4) return 2.0f;
    if (n == 3) return 1.5f;
    if (n == 2) return 1.25f;
    return 1.0f;
}

// startAge < 0 delays the pop-up (e.g. until an arrow lands).
static void AddPopup(Cell cell, int men, float startAge)
{
    Vector2 pos = CellCenter(cell);
    pos.y -= 14;

    // Several hits on the same unit at the same moment: show one total.
    for (int p = 0; p < popupCount; p++)
        if (popups[p].age == startAge && popups[p].pos.x == pos.x && popups[p].pos.y == pos.y) {
            popups[p].men += men;
            return;
        }

    if (popupCount >= MAX_POPUPS)
        return;
    popups[popupCount].pos = pos;
    popups[popupCount].men = men;
    popups[popupCount].age = startAge;
    popupCount++;
}

static void ShootArrow(int attacker, int target)
{
    if (arrowCount >= MAX_ARROWS)
        return;
    arrows[arrowCount].from = CellCenter(units[attacker].cell);
    arrows[arrowCount].to = CellCenter(units[target].cell);
    arrows[arrowCount].age = 0.0f;
    arrowCount++;
}

// One side of a fight:  losses = k * attack * bonus / defense * random(0.8 .. 1.2) * factor
static void Hit(int attacker, int defender, float bonus, float factor)
{
    const ClassStats *a = StatsOf(&units[attacker]);
    const ClassStats *d = StatsOf(&units[defender]);
    float random = GetRandomValue(80, 120) / 100.0f;
    float losses = COMBAT_K * a->attack * bonus / d->defense * random * factor;

    int men = (int)(losses + 0.5f);
    if (men > units[defender].men)
        men = units[defender].men;
    units[defender].men -= men;

    // An archer's hit shows up when its arrow lands.
    bool archer = units[attacker].unitClass == CLASS_ARCHER;
    if (archer)
        ShootArrow(attacker, defender);
    AddPopup(units[defender].cell, men, archer ? -ARROW_FLIGHT : 0.0f);
}

void Attack(int attacker, int target)
{
    bool ranged = Distance(units[attacker].cell, units[target].cell) == 2;

    if (ranged) {
        Hit(attacker, target, 1.0f, RANGED_FACTOR);   // no bonus, no strike-back
    } else {
        Hit(attacker, target, SurroundBonus(target, units[attacker].side), 1.0f);
        if (IsAlive(&units[target]))
            Hit(target, attacker, 1.0f, 1.0f);        // the defender strikes back
    }
    units[attacker].attacked = true;
}

void ResolveAttacks(void)
{
    for (int k = 0; k < unitCount; k++) {
        if (!units[k].wantsAttack)
            continue;
        units[k].wantsAttack = false;

        // Attack the enemy in range with the fewest men (finish off weak units).
        int best = -1;
        for (int e = 0; e < unitCount; e++)
            if (CanAttack(k, e) && (best < 0 || units[e].men < units[best].men))
                best = e;
        if (best >= 0)
            Attack(k, best);
    }
}

// ================================================================ group orders

const char *OrderName(Order o)
{
    switch (o) {
        case ORDER_ADVANCE: return "Advance";
        case ORDER_HOLD:    return "Hold";
        default:            return "Charge";
    }
}

const char *OrderHelp(Order o)
{
    switch (o) {
        case ORDER_ADVANCE: return "march forward in formation";
        case ORDER_HOLD:    return "stay, fight what is in range";
        default:            return "every unit runs at the nearest enemy";
    }
}

// Move a list of units, each toward its own goal, then mark them to attack.
// Units closest to their goal move first, so the front ranks clear the way.
// Returns how many units changed cell.
static int MoveUnits(int list[], Cell goals[], int count)
{
    // Insertion sort by distance to goal (list and goals move together).
    for (int a = 1; a < count; a++) {
        int unit = list[a];
        Cell goal = goals[a];
        int d = DistanceSquared(units[unit].cell, goal);
        int b = a - 1;
        while (b >= 0 && DistanceSquared(units[list[b]].cell, goals[b]) > d) {
            list[b + 1] = list[b];
            goals[b + 1] = goals[b];
            b--;
        }
        list[b + 1] = unit;
        goals[b + 1] = goal;
    }

    int moved = 0;
    for (int n = 0; n < count; n++) {
        if (MoveUnitToward(list[n], goals[n]))
            moved++;
        units[list[n]].wantsAttack = true;
    }
    return moved;
}

// Collect the living units of group g. Returns how many.
static int GroupList(GroupId g, int list[])
{
    int count = 0;
    for (int k = 0; k < unitCount; k++)
        if (units[k].group == g && IsAlive(&units[k]))
            list[count++] = k;
    return count;
}

Cell GroupCentre(GroupId g)
{
    int list[MAX_UNITS];
    int count = GroupList(g, list);
    if (count == 0)
        return (Cell){ 0, 0 };

    int sumI = 0, sumJ = 0;
    for (int n = 0; n < count; n++) {
        sumI += units[list[n]].cell.i;
        sumJ += units[list[n]].cell.j;
    }
    return (Cell){ (sumI + count / 2) / count, (sumJ + count / 2) / count };
}

void HoldGroup(GroupId g)
{
    int list[MAX_UNITS];
    int count = GroupList(g, list);
    for (int n = 0; n < count; n++)
        units[list[n]].wantsAttack = true;
}

int GiveOrder(GroupId g, Order o)
{
    int list[MAX_UNITS];
    Cell goals[MAX_UNITS];
    int count = GroupList(g, list);
    int moving = 0;

    if (o == ORDER_HOLD) {
        HoldGroup(g);
        return 0;
    }

    // Units already in contact stay where they are and fight.
    for (int n = 0; n < count; n++) {
        int k = list[n];
        units[k].wantsAttack = true;
        if (EnemyInRange(k))
            continue;

        Cell goal = units[k].cell;
        if (o == ORDER_ADVANCE) {
            // Straight ahead: up the map for Hannibal, down for Rome.
            goal.j += (units[k].side == SIDE_CARTHAGE) ? -GRID_ROWS : GRID_ROWS;
        } else {
            int e = NearestEnemy(k);
            if (e >= 0)
                goal = units[e].cell;
        }
        list[moving] = k;
        goals[moving] = goal;
        moving++;
    }
    return MoveUnits(list, goals, moving);
}

void MoveGroupTo(GroupId g, Cell destination)
{
    int list[MAX_UNITS];
    Cell goals[MAX_UNITS];
    int count = GroupList(g, list);

    // Shift every unit by the same amount, so the group keeps its shape.
    Cell centre = GroupCentre(g);
    int di = destination.i - centre.i;
    int dj = destination.j - centre.j;
    for (int n = 0; n < count; n++)
        goals[n] = (Cell){ units[list[n]].cell.i + di, units[list[n]].cell.j + dj };

    MoveUnits(list, goals, count);
}

void ChargeEnemy(GroupId g, int enemy)
{
    int list[MAX_UNITS];
    Cell goals[MAX_UNITS];
    int count = GroupList(g, list);
    int moving = 0;

    for (int n = 0; n < count; n++) {
        int k = list[n];
        units[k].wantsAttack = true;
        if (EnemyInRange(k))
            continue;   // already fighting
        list[moving] = k;
        goals[moving] = units[enemy].cell;
        moving++;
    }
    MoveUnits(list, goals, moving);
}

void PlanRomanTurn(void)
{
    int list[MAX_UNITS];
    Cell goals[MAX_UNITS];
    int moving = 0;

    for (int k = 0; k < unitCount; k++) {
        if (units[k].side != SIDE_ROME || !IsAlive(&units[k]))
            continue;
        units[k].wantsAttack = true;
        if (EnemyInRange(k))
            continue;   // already fighting: stay

        int e = NearestEnemy(k);
        if (e < 0)
            continue;
        list[moving] = k;
        goals[moving] = units[e].cell;
        moving++;
    }
    MoveUnits(list, goals, moving);
}

// ================================================================ pop-ups and arrows

void UpdateEffects(float dt)
{
    // Age every pop-up and arrow, and keep only the ones that aren't finished.
    int kept = 0;
    for (int p = 0; p < popupCount; p++) {
        popups[p].age += dt;
        if (popups[p].age < POPUP_LIFE)
            popups[kept++] = popups[p];
    }
    popupCount = kept;

    kept = 0;
    for (int a = 0; a < arrowCount; a++) {
        arrows[a].age += dt;
        if (arrows[a].age < ARROW_FLIGHT)
            arrows[kept++] = arrows[a];
    }
    arrowCount = kept;
}

void ClearEffects(void)
{
    popupCount = 0;
    arrowCount = 0;
}
