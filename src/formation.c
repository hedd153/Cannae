// formation.c — where each unit stands when an army is deployed.
//
// The battlefield (48 x 32 cells): the river runs down the left side (about
// columns 3-10), the mountains down the right side (about columns 37-43), so
// the armies fight in columns 11-36. Rome deploys at the top, Hannibal below.
#include "formation.h"
#include <stdio.h>

// Add one unit of `group` on every cell of a row, from column colFrom to colTo.
static void AddLine(Slot slots[], int *count, GroupId group, int colFrom, int colTo, int row)
{
    for (int i = colFrom; i <= colTo; i++) {
        slots[*count].group = group;
        slots[*count].cell = (Cell){ i, row };
        (*count)++;
    }
}

const char *FormationName(Formation f)
{
    return (f == FORMATION_STRAIGHT) ? "Straight line" : "Hannibal's crescent";
}

const char *FormationDescription(Formation f)
{
    if (f == FORMATION_STRAIGHT)
        return "One even line: infantry in the centre,\ncavalry on both wings.";
    return "Gauls and Spaniards bulge toward Rome,\nAfrican veterans wait on the wings.";
}

int CarthageFormation(Formation f, Slot slots[])
{
    int n = 0;

    if (f == FORMATION_STRAIGHT) {
        AddLine(slots, &n, GROUP_SKIRMISHERS, 20, 28, 18);       // slingers in front
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 12, 15, 20);      // left wing, by the river
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 12, 15, 21);
        AddLine(slots, &n, GROUP_LEFT_AFRICANS, 16, 18, 20);
        AddLine(slots, &n, GROUP_LEFT_AFRICANS, 17, 18, 21);
        AddLine(slots, &n, GROUP_CENTRE, 19, 28, 20);            // centre, two ranks
        AddLine(slots, &n, GROUP_CENTRE, 19, 28, 21);
        AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 29, 31, 20);
        AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 29, 30, 21);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 32, 35, 20);     // right wing, by the hills
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 32, 35, 21);
    } else {
        // Centre: a crescent 13 columns wide (17 to 29), symmetric around column 23.
        // bulge[c] = how many rows column c is pushed toward the Romans, taken from
        // a circle: round(4 * (1 - (x/6)^2)) for x = -6 .. 6.
        static const int bulge[13] = { 0, 1, 2, 3, 4, 4, 4, 4, 4, 3, 2, 1, 0 };
        for (int c = 0; c < 13; c++) {
            int col = 17 + c;
            int front = 21 - bulge[c];
            AddLine(slots, &n, GROUP_CENTRE, col, col, front);             // the arc (13 units)
            if (c >= 3 && c <= 9)
                AddLine(slots, &n, GROUP_CENTRE, col, col, front + 1);     // 2nd rank in the middle (7)
            if (c >= 2 && c <= 10)
                AddLine(slots, &n, GROUP_SKIRMISHERS, col, col, front - 2); // slinger screen (9)
        }

        // African veterans: a deep column on each side, set back behind the tips.
        for (int row = 21; row <= 25; row++) {
            AddLine(slots, &n, GROUP_LEFT_AFRICANS, 15, 15, row);
            AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 31, 31, row);
        }

        // Cavalry on both flanks.
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 10, 13, 21);
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 10, 13, 22);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 33, 36, 21);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 33, 36, 22);
    }
    return n;
}

const char *DifficultyName(Difficulty d)
{
    return (d == DIFFICULTY_HISTORICAL) ? "Historically accurate" : "Fun";
}

const char *DifficultyDescription(Difficulty d)
{
    if (d == DIFFICULTY_HISTORICAL)
        return "Rome fields 95 units, 86,000 men,\nas at Cannae. Very hard.";
    return "Rome fields 57 units, 51,200 men:\nabout as strong as Hannibal.";
}

int RomanFormation(Slot slots[], Difficulty d)
{
    int n = 0;
    if (d == DIFFICULTY_HISTORICAL) {
        AddLine(slots, &n, GROUP_VELITES, 16, 30, 10);           // light troops in front (15)
        for (int row = 4; row <= 8; row++)
            AddLine(slots, &n, GROUP_LEGIONS, 17, 30, row);      // deep block: 14 wide, 5 deep (70)
        AddLine(slots, &n, GROUP_ROMAN_CAVALRY, 11, 15, 7);      // Roman cavalry by the river (5)
        AddLine(slots, &n, GROUP_ALLIED_CAVALRY, 32, 36, 7);     // allied cavalry by the hills (5)
    } else {
        AddLine(slots, &n, GROUP_VELITES, 18, 28, 10);           // 11
        for (int row = 5; row <= 8; row++)
            AddLine(slots, &n, GROUP_LEGIONS, 19, 28, row);      // 10 wide, 4 deep (40)
        AddLine(slots, &n, GROUP_ROMAN_CAVALRY, 14, 16, 7);      // 3
        AddLine(slots, &n, GROUP_ALLIED_CAVALRY, 31, 33, 7);     // 3
    }
    return n;
}

void CheckFormation(const char *name, const Slot slots[], int count)
{
    for (int a = 0; a < count; a++) {
        if (!IsPassable(slots[a].cell))
            printf("WARNING: %s: slot %d (%d, %d) is not passable\n",
                   name, a, slots[a].cell.i, slots[a].cell.j);
        for (int b = a + 1; b < count; b++)
            if (slots[a].cell.i == slots[b].cell.i && slots[a].cell.j == slots[b].cell.j)
                printf("WARNING: %s: slots %d and %d share cell (%d, %d)\n",
                       name, a, b, slots[a].cell.i, slots[a].cell.j);
    }
}
