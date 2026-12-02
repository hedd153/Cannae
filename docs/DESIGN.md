# Cannae — Design Notes

> Status: **design phase**. Decisions in sections 3–8 are settled. Items under *Open questions* are **not decided**: ask the user before choosing. Items under *Later* are deliberately postponed.

## 1. Concept

- Small, **turn-based** strategy game in **C + raylib**.
- The player is **Hannibal** at the **Battle of Cannae (216 BC)**, against the Roman army (AI).
- Scope: **one battle**, not the whole Second Punic War.
- Core fantasy: reproduce (or fail to reproduce) the **double envelopment**: a weak centre that bends back while the wings and cavalry close around the Romans. It should **emerge from the rules** (the **surround bonus**, see 5.1), not be scripted.

## 2. Inspirations

| Game | What to take from it |
|---|---|
| *The Great Battles of Hannibal* (PC, from GMT's *SPQR*) | Troop quality and cohesion; battle ends on rout or turn limit |
| *Commands & Colors: Ancients* | Left / centre / right thinking; simple, readable rules |
| *Field of Glory II* | Morale, facing, flank attacks (postponed: see *Later*) |
| *Ancient Battle: Hannibal* | Terrain as an advantage |

Known challenge: in many games (e.g. Total War's Cannae scenario) the envelopment rarely happens as it did historically. The surround bonus must be strong enough to make it work.

## 3. Game structure (current version)

```
Briefing → Choose the Roman formation → Deployment (preset or custom formation) → Battle (15 turns max) → Result: Victory / Defeat
```

### 3.0 Army sizes ✅
- Single mode (the old "historically accurate" mode was removed): Rome fields **42 units, 36,600 men** (27 legions, 9 velites, 3 + 3 cavalry), clearly weaker than Hannibal's 50,100.
- After the result screen, Enter goes back to the choice of Roman formation.

### 3.1 Briefing
Short historical text: situation, forces, objective.

### 3.2 Deployment: **preset or custom formation** ✅
- The player **chooses one formation from a list** (hovering a choice previews it on the map); units are placed automatically.
- Prototype formations ✅: **straight line** and **"Hannibal's crescent"** (forward-bulging centre of Gauls/Spaniards, African veterans held back on the wings, cavalry on both flanks; the slingers stand in **two bands** in front of the horns, 5 left and 4 right, with a gap in the middle). More can be added later.
- **Your own formation** ✅ (third choice): the player places **one block per group**, Tetris-style: a **tray slides down from the top** of the screen showing the 6 blocks, each with the group's straight-line shape (cavalry 4×2, Africans 3+2, centre 10×2, slingers 9×1). The player **clicks a block in the tray** (or presses 1–6), in any order; it then follows the mouse (blue if it fits, red if not). **Left-click** places it, **R** rotates it 90°, **right-click** puts it back in the tray. Clicking a placed block picks it up again; right-clicking it sends it back to the tray. **Enter** marches the army out once all 6 are placed. Blocks must lie entirely inside the **deploy zone** (rows 16–25, columns 10–36, passable cells only, outlined in light blue) and not overlap.
- Hannibal's units **march out of the bottom camp** into position, one after the other ✅.
- **Choose your opponent** ✅ (before choosing your own formation; hovering previews it, and the chosen Romans stay faded on the map while you pick yours). The Roman units then **march out of the top camp** into it:
  - **The great block** (historical): velites in front, legions 9 wide × 3 deep, cavalry on both wings.
  - **The wedge**: legions in a triangle (1 + 3 + 5 + 7 on a base of 11) pointing at Hannibal's centre, velites in two bands beside the tip, cavalry on both wings.
- Space skips the march.

### 3.3 Battle
- **Turn limit: 15 turns** ✅ (was 10)
- **Hannibal plays first** ✅
- Each turn:
  1. **Player phase**: the player gives **one order to each group** (see 3.5) ✅
  2. **Roman AI phase** ✅: **all Roman units move at the same time** (each to the cell it wants, toward the nearest enemy), then, once they have all arrived, **all their attacks resolve at once**.
  3. **End check**
- **Every order works the same way** ✅: the group's units move (up to their movement, as far as they can), then each one **attacks once** an enemy in range (the weakest one). Units already in contact with an enemy stay and fight instead of moving (except for "move to a cell").
- Groups that got no order when the turn ends **hold**: they fight whatever is in range.
- The battle ends after turn 15, or earlier if one army is completely destroyed.

### 3.5 Groups and orders ✅
The player commands **groups**, not single units. Hannibal's army has 6 groups:

| Group | Class | Troops | Units |
|---|---|---|---|
| Left wing cavalry | cavalry | Spanish & Gallic cavalry | 8 |
| Left Africans | infantry | African veteran infantry | 5 |
| Centre | infantry | Gallic & Spanish infantry | 20 |
| Right Africans | infantry | African veteran infantry | 5 |
| Right wing cavalry | cavalry | Numidian cavalry | 8 |
| Skirmishers | archers | Balearic slingers | 9 |

(The Roman AI's groups, for names only: Velites, Legions, Roman cavalry, Italian allied cavalry.)

Controls:
- **Left-click** one of your units (or a row of the groups panel) → select its group. **Right-click** → deselect (a right drag scrolls the map).
- With a group selected, its **range** is outlined in light blue (every cell at least one of its units can reach this turn) ✅. **Left-click the map** → the whole group moves there **keeping its shape** (a ghost preview shows where; units go as far as their range allows); **left-click an enemy** → the group **charges** it.
- **G** → every group that hasn't acted charges. If none of their units can move, a notice **"Units cannot advance further"** appears in the top-right corner ✅.
- **Space / Enter** or the **End turn** button → end the turn.
- **Undo turn** button or **Z** → everything goes back to how it was at the start of this turn (units, losses), so the orders can be given again ✅. It cannot go back past the Roman move.
- A side panel lists the groups (units, men, ready / done / destroyed); units of groups that have acted **pulse between light and dark blue** (so they never look like dead, black units).

### 3.4 Result ✅
Victory is computed from the **casualty ratios** relative to each army's **initial size**:

$$r_C = \frac{\text{Carthaginian losses}}{\text{Carthaginian initial strength}}, \qquad r_R = \frac{\text{Roman losses}}{\text{Roman initial strength}}$$

$$\Delta = r_R - r_C$$

- $\Delta > 0$ (Rome lost proportionally more) → **Victory**
- $\Delta \le 0$ → **Defeat**
- Losses = men actually killed in combat.
- The result screen does **not** show the formula ✅: it says VICTORY / DEFEAT and
  "The Romans have lost X% of their power" / "Carthage has lost Y% of its power" ($r_R$ and $r_C$ as percentages).
  $\Delta$ will later be used for victory levels.

No endings and no post-battle decision for now: see *Later*.

## 4. Units ✅

**About 100 units on the map** ✅, like the reference image (not one figure per soldier). Each unit stands for a block of men; its **strength** (men) is what the casualty ratios use. Split ✅: **Rome 42 units (36,600 men), Carthage 55 units (50,100 men)** (the historical 86,000 Romans were dropped as too hard).

Stats per unit: **strength** (men), **attack**, **defense**, **movement** (cells/turn). No facing, no morale (see *Later*).

**Three classes** ✅, each with its own shape: **infantry = circle, cavalry = square, archers = triangle** (archers = anyone who shoots: slingers, javelin-armed velites). Stats depend on **class and side**; the ethnicity (Gauls, Spaniards, Africans, Numidians...) is a name only ✅.

A unit whose strength reaches 0 is **destroyed**: it stays on the map **in black**, no longer fights and no longer blocks movement ✅.

Placeholder stats (table `CLASS_STATS` in `src/unit.c`, to tune by playtesting):

| Side | Class | Units | Men each | Attack | Defense | Move | Notes |
|---|---|---|---|---|---|---|---|
| Carthage | infantry | 30 | 1000 | 6 | 6 | 2 | |
| Carthage | cavalry | 16 | 750 | 7 | 7 | 4 | a bit stronger than infantry |
| Carthage | archers | 9 | 900 | 4 | 3 | 3 | ranged |
| Rome | infantry | 27 | 1000 | 6 | 6 | 2 | |
| Rome | cavalry | 6 | 400 | 7 | 7 | 4 | a bit stronger than infantry |
| Rome | archers | 9 | 800 | 3 | 3 | 3 | ranged |

Generals: **no effect yet** ✅; not on the map in the prototype.

## 5. Core mechanics

1. **Square grid**, screen-aligned, on the map image (see section 7), with terrain: river, camp, mountains, town, open ground, out-of-bounds.
2. **8-direction movement** on the grid (diagonals allowed) ✅.
3. **Movement** ✅: **friendly units never block**: a unit can pass through them, and if it stops on a cell held by a friend of **another group**, that friend steps aside to a free neighbouring cell (or swaps places if there is none). E.g. the centre can advance through its own slingers; the velites fall back through the legions. **Enemy units block** movement.
   - **Close ranks** ✅: after a group moves (any order, both sides), if it has lost units, its survivors close the gaps on the way: they step toward the group's centre until it forms a compact lump. Free (no turn cost), at most `move` extra steps per unit; units in contact with the enemy stay put so the fighting line holds.
4. **Terrain** ✅: **river, mountains, the town of Cannae and out-of-bounds are impassable**; camps and open ground are passable. Camp effects: see *Later*.
5. **Surrounding is rewarded**: the more units attack the same enemy from around it, the bigger the bonus (see 5.1).
6. **No command limit:** every group can act each turn.
7. **Melee + ranged** ✅: most units fight in melee (adjacent cells, including diagonals). Light troops (velites, slingers) can also **attack at range 2 to 4** (was 2 only; constant `RANGED_RANGE` in `src/unit.h`) with **75% of melee damage** (losses × 0.75); the target **does not strike back**.
8. **Combat resolution: formula + small random factor** ✅ (see 5.1).

### 5.1 Combat ✅

When unit A attacks unit B:

$$\text{losses}_B = k \cdot \frac{\text{attack}_A \times \text{bonus} \times \text{class}}{\text{defense}_B} \times \varepsilon, \qquad \varepsilon \in [0.8,\ 1.2] \text{ (uniform random)}$$

- $k$: scaling constant in men **$k = 150$** ✅ (was 100; raised by half to make fights bloodier). Tune by playtesting.
- **bonus = surround bonus**, from the number $n$ of A's side units **adjacent** to B. $n$ **includes the attacker A** (a lone attacker has $n = 1$) ✅. Units shooting from range (not adjacent) **do not count** toward $n$, and **ranged attacks never get the surround bonus** (always ×1, then ×0.75 for range) ✅.

  | $n$ | 1 | 2 | 3 | 4+ |
  |---|---|---|---|---|
  | bonus | ×1 | ×1.25 | ×1.5 | ×2 |

- **In melee the defender strikes back** in the same attack, using its own attack against the attacker's defense, **without** the surround or rear bonus (but with its class advantage) (and with its own $\varepsilon$).
- **Rear attack** ✅: a melee attack from **behind** the target multiplies the bonus by **×1.5** (stacks with the surround bonus). The Romans face south, so their rear is **north** (attacker on a smaller row); Hannibal's army faces north, so its rear is south. Ranged attacks and strike-backs never get it.
- **Class advantage (infantry > cavalry = archers)** ✅ (was a rock-paper-scissors cycle): infantry hits cavalry **×2** and archers **×3**; cavalry and archers are **even (×1)**; cavalry hits infantry ×1/2, archers hit infantry ×1/3; ×1 for the same class. It applies to every hit: melee, ranged and strike-backs.
- Example: African infantry (attack 6) hit a legion (defense 6, same class: ×1) that has 3 Carthaginian units around it: $150 \times \frac{6 \times 1.5 \times 1}{6} \times \varepsilon = 225\,\varepsilon$, so between 180 and 270 Roman losses.

## 6. Enemy AI (Rome)

- Simple: **advance and attack the nearest enemy unit**, with the mass pushing through the centre.
- Historically accurate: the Romans relied on weight in the centre.

## 7. Map, grid and visuals

Map images (the user holds the rights to all of them):

| File | Role |
|---|---|
| `assets/updated map 2.png` (1536×1024 px) | **Game background** ✅. Expanded map: river down the left, two camps beside it, a mountain ridge down the right and the walled town of Cannae beside it. |
| `assets/updated map.png` (1289×1221 px) | Previous game background. No longer used. |
| `assets/cannae_map_rotated.png` (1843×1741 px) | Previous game background (the troop-free map rotated by 37°). No longer used. |
| `assets/cannae_map_clean.png` (1537×1023 px) | Original troop-free map (source of the rotated one). Not drawn in game. |
| `assets/cannae_map.png` (1233×718 px) | **Visual reference only**: intended look and historical deployment (Carthage purple crescent, Roman dark-red blocks, light troops as circles, generals as portraits). |

![Game background](../assets/updated%20map%202.png)

![Visual reference](../assets/cannae_map.png)

Notes: there are no roads on the map. The river is a continuous barrier from the top edge to the bottom edge; the mountains (rows 2-30) and the town are impassable, so the armies fight in the corridor between river and hills (about columns 11-36). The background can be replaced later by a better version (then update `GRID_COLS` / `GRID_ROWS` in `src/grid.h` and `assets/terrain.txt`).

### 7.1 Grid: normal square grid on a rotated map ✅

The **map image is rotated** (once, offline), not the grid. In game the grid is a plain screen-aligned square grid:

$$x = O_x + i\,s, \qquad y = O_y + j\,s \qquad\qquad i = \left\lfloor \frac{x - O_x}{s} \right\rfloor, \qquad j = \left\lfloor \frac{y - O_y}{s} \right\rfloor$$

(with $x, y$ in **map/world coordinates**, i.e. after undoing the camera; see 7.3).

- Rotation used to make the background: θ = 37°, from the reference map's Roman line, from (470, 10) to (960, 380) px: $\theta = \arctan(370/490) \approx 37^\circ$.
- After rotation: Romans deploy at the **top**, Carthaginians at the **bottom**, the river on the **left** side.

### 7.2 Grid parameters (starting values, adjust visually)

- **Cell size s = 32 px**, origin $O = (0, 0)$.
- Map 1536×1024 px → **48 × 32 cells**.
- **8-direction movement** (diagonals allowed) ✅.
- Terrain per cell (river, camp, open ground, out-of-bounds) is stored in a hand-made **terrain table**: `assets/terrain.txt`, one line per row, one character per cell: `.` open ground, `~` river, `C` camp, `#` out of bounds.
- **Debug overlay** (key toggle) drawing the grid and terrain on the map, to check alignment and paint the terrain table.

### 7.3 Window and camera

- **Windowed** game ✅ (e.g. 1280×800).
- The map is bigger than the window → **camera** (raylib `Camera2D`): scroll with arrow keys / mouse drag, zoom with the mouse wheel. Mouse clicks are converted to map coordinates with `GetScreenToWorld2D` before computing the cell.

### 7.4 Drawing ✅

- `cannae_map_rotated.png` as background.
- Units are drawn by class (**infantry circle, cavalry square, archers triangle**), centred on their cell: **Hannibal's troops blue, Roman troops red, destroyed units black** ✅. No facing.
- Wounded units: a small strength bar under the shape. The selected group has yellow rings.
- **Casualties** ✅: every hit shows a "-183" pop-up above the unit that lost men; the top bar shows both armies' men and % lost.
- **Arrows** ✅: when an archer unit attacks (at range or in melee) an arrow flies along a small arc to its target; the casualty pop-up appears when it lands.
- No emblems.

## 8. Tech

- **C + raylib** (Windows).
- Drawing primitives needed:
  ```c
  DrawTexture(map, 0, 0, WHITE);   // background map
  DrawCircle(x, y, r, BLUE);       // unit
  ```
- Keep the code simple and readable: learning project, possibly the final project of the user's C course (only requirement: written in **C**).

## 9. Open questions

- [ ] *(none right now)*

## 10. Later (postponed on purpose)

- [ ] **Endings + post-battle decision** ("March on Rome?", rest and recruit, court the Italian allies). **Remind the user about this** once the battle works.
- [ ] **Victory levels** (marginal / decisive / total) based on Δ.
- [ ] **Morale and routs.** Draft rules: a unit routs when its morale drops below 30% of its starting morale; it stops fighting, flees toward its own map edge (Rome: top, Carthage: bottom) and disappears at the edge; no rallying; routs can spread to adjacent friendly units; remaining men of routed units count as losses.
- [ ] **Facing** (units turning) with side-flank bonuses. A fixed rear bonus already exists (5.1).
- [ ] **Generals' effect** (e.g. bonus to nearby units).
- [ ] **Terrain effects**: camp movement costs, combat modifiers (river, hill).
- [ ] **General portraits** (Hannibal, Varro, Paullus...).
