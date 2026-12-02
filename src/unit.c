// unit.c — unit classes, groups, and the list of units on the map.
#include "unit.h"
#include <math.h>

#define MARCH_SPEED 260.0f   // map pixels per second

// Placeholder values, to be tuned by playtesting.  [side][class]
// Totals: Carthage 30 inf x 1000 + 16 cav x 750 + 9 archers x 900 = 50,100 men in 55 units
//         Rome     27 inf x 1000 +  6 cav x 400 +  9 archers x 800 = 36,600 men in 42 units
const ClassStats CLASS_STATS[2][CLASS_COUNT] = {
    // SIDE_CARTHAGE     name        men  att def move ranged
    { { "Infantry",  1000, 6, 6, 2, false },
      { "Cavalry",    750, 7, 7, 4, false },   // a bit stronger than infantry
      { "Archers",    900, 4, 3, 3, true  } },
    // SIDE_ROME
    { { "Infantry",  1000, 6, 6, 2, false },
      { "Cavalry",    400, 7, 7, 4, false },   // a bit stronger than infantry
      { "Archers",    800, 3, 3, 3, true  } },
};

const GroupInfo GROUPS[GROUP_COUNT] = {
    //  group name             troops                        side            class
    { "Left wing cavalry",  "Spanish & Gallic cavalry",   SIDE_CARTHAGE, CLASS_CAVALRY  },
    { "Left Africans",      "African veteran infantry",   SIDE_CARTHAGE, CLASS_INFANTRY },
    { "Centre",             "Gallic & Spanish infantry",  SIDE_CARTHAGE, CLASS_INFANTRY },
    { "Right Africans",     "African veteran infantry",   SIDE_CARTHAGE, CLASS_INFANTRY },
    { "Right wing cavalry", "Numidian cavalry",           SIDE_CARTHAGE, CLASS_CAVALRY  },
    { "Skirmishers",        "Balearic slingers",          SIDE_CARTHAGE, CLASS_ARCHER   },
    { "Velites",            "Roman velites",              SIDE_ROME,     CLASS_ARCHER   },
    { "Legions",            "Roman legionaries",          SIDE_ROME,     CLASS_INFANTRY },
    { "Roman cavalry",      "Roman cavalry",              SIDE_ROME,     CLASS_CAVALRY  },
    { "Allied cavalry",     "Italian allied cavalry",     SIDE_ROME,     CLASS_CAVALRY  },
};

Unit units[MAX_UNITS];
int unitCount = 0;

void ClearUnits(void)
{
    unitCount = 0;
}

int AddUnit(GroupId group, Cell target, Vector2 start, float spawnTime)
{
    if (unitCount >= MAX_UNITS)
        return -1;

    Unit *u = &units[unitCount];
    u->group = group;
    u->side = GROUPS[group].side;
    u->unitClass = GROUPS[group].unitClass;
    u->men = CLASS_STATS[u->side][u->unitClass].men;
    u->startMen = u->men;
    u->cell = target;
    u->pos = start;
    u->spawnTime = spawnTime;
    u->visible = false;
    u->attacked = false;
    u->wantsAttack = false;
    return unitCount++;
}

bool IsAlive(const Unit *u)
{
    return u->men > 0;
}

const ClassStats *StatsOf(const Unit *u)
{
    return &CLASS_STATS[u->side][u->unitClass];
}

int UnitAtCell(Cell c)
{
    for (int k = 0; k < unitCount; k++) {
        if (IsAlive(&units[k]) && units[k].cell.i == c.i && units[k].cell.j == c.j)
            return k;
    }
    return -1;
}

void UpdateUnitMovement(float time, float dt)
{
    for (int k = 0; k < unitCount; k++) {
        Unit *u = &units[k];

        if (!u->visible) {
            if (time < u->spawnTime)
                continue;          // still waiting in the camp
            u->visible = true;
        }

        // Glide toward the centre of the unit's cell at a constant speed.
        Vector2 target = CellCenter(u->cell);
        float dx = target.x - u->pos.x;
        float dy = target.y - u->pos.y;
        float distance = sqrtf(dx * dx + dy * dy);
        float step = MARCH_SPEED * dt;

        if (distance <= step) {
            u->pos = target;
        } else {
            u->pos.x += dx / distance * step;
            u->pos.y += dy / distance * step;
        }
    }
}

bool AllUnitsSettled(void)
{
    for (int k = 0; k < unitCount; k++) {
        Vector2 target = CellCenter(units[k].cell);
        if (!units[k].visible || units[k].pos.x != target.x || units[k].pos.y != target.y)
            return false;
    }
    return true;
}

void SnapAllUnits(void)
{
    for (int k = 0; k < unitCount; k++) {
        units[k].visible = true;
        units[k].pos = CellCenter(units[k].cell);
    }
}

int TotalMen(Side side)
{
    int total = 0;
    for (int k = 0; k < unitCount; k++)
        if (units[k].side == side)
            total += units[k].men;
    return total;
}

int StartMen(Side side)
{
    int total = 0;
    for (int k = 0; k < unitCount; k++)
        if (units[k].side == side)
            total += units[k].startMen;
    return total;
}

int GroupUnitsAlive(GroupId g)
{
    int count = 0;
    for (int k = 0; k < unitCount; k++)
        if (units[k].group == g && IsAlive(&units[k]))
            count++;
    return count;
}

int GroupMen(GroupId g)
{
    int total = 0;
    for (int k = 0; k < unitCount; k++)
        if (units[k].group == g)
            total += units[k].men;
    return total;
}
