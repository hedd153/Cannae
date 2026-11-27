# Cannae — Design Notes

> Status: **design phase**. Decisions in sections 3–8 are settled. Items under *Open questions* are **not decided**: ask the user before choosing. Items under *Later* are deliberately postponed.

## 1. Concept

- Small, **turn-based** strategy game in **C + raylib**.
- The player is **Hannibal** at the **Battle of Cannae (216 BC)**, against the Roman army (AI).
- Scope: **one battle**, not the whole Second Punic War.
- Core fantasy: reproduce (or fail to reproduce) the **double envelopment**: a weak centre that bends back while the wings and cavalry close around the Romans. It should **emerge from the rules** (flank bonuses, morale), not be scripted.

## 2. Inspirations

| Game | What to take from it |
|---|---|
| *The Great Battles of Hannibal* (PC, from GMT's *SPQR*) | Troop quality and cohesion; battle ends on rout or turn limit |
| *Commands & Colors: Ancients* | Left / centre / right thinking; simple, readable rules |
| *Field of Glory II* | Morale, facing, flank attacks |
| *Ancient Battle: Hannibal* | Terrain as an advantage |

Known challenge: in many games (e.g. Total War's Cannae scenario) the envelopment rarely happens as it did historically. Flank/rear bonuses and morale must be strong enough to make it work.

## 3. Game structure (current version)

```
Briefing → Deployment (preset formation) → Battle (10 turns max) → Result: Victory / Defeat
```

### 3.1 Briefing
Short historical text: situation, forces, objective.

### 3.2 Deployment: **preset formations** ✅
- The player **chooses one formation from a list**; units are placed automatically.
- At least: **"Hannibal's crescent"** (historical: forward-bulging centre of Gauls/Spaniards, African veterans on the wings, cavalry on both flanks, river on one side) and a **straight line**. More can be added.
- The Roman deployment is fixed (historical: deep blocks in the centre, cavalry on the wings, light troops in front).

### 3.3 Battle
- **Turn limit: 10 turns** ✅
- **Hannibal plays first** ✅
- Each turn:
  1. **Player phase**: the player can **move and attack with every unit** (no command limit) ✅
  2. **Roman AI phase**
  3. **Morale / rout checks**
  4. **End check**
- The battle ends after turn 10, or earlier if one army is completely routed/destroyed.

### 3.4 Result ✅
Victory is computed from the **casualty ratios** relative to each army's **initial size**:

$$r_C = \frac{\text{Carthaginian losses}}{\text{Carthaginian initial strength}}, \qquad r_R = \frac{\text{Roman losses}}{\text{Roman initial strength}}$$

$$\Delta = r_R - r_C$$

- $\Delta > 0$ (Rome lost proportionally more) → **Victory**
- $\Delta \le 0$ → **Defeat**
- Show $\Delta$ (and both ratios) on the result screen. It will later be used for victory levels.

No endings and no post-battle decision for now: see *Later*.

## 4. Units ✅

**About 150 units on the map** ✅, like the reference image (not one figure per soldier). Each unit stands for a block of men; its **strength** (men) is what the casualty ratios use. Proposed split, close to the historical ratio (~86,000 Romans vs ~50,000 Carthaginians): **Rome ≈ 95 units, Carthage ≈ 55 units**. To confirm.

Stats per unit: **strength** (men), **morale**, **attack**, **defense**, **movement** (cells/turn), **facing**.

| Unit | Side | Role |
|---|---|---|
| Roman heavy infantry (legions) | Rome | Strong, deep, pushes through the centre |
| Light infantry / skirmishers (velites) | Both | Weak, fast, screen the main lines |
| Gallic & Spanish infantry | Carthage | Centre of the crescent; must give ground without breaking |
| African veteran infantry | Carthage | Wings; turn inward to hit the Roman flanks |
| Cavalry | Both (Carthage stronger) | Beat the enemy cavalry, then hit the Roman rear |
| Generals | Both | Present on the map (effect to define later, e.g. morale bonus nearby) |

Exact stat values: to be set during the prototype and tuned by playtesting.

## 5. Core mechanics

1. **Square grid**, screen-aligned, on a rotated map image (see section 7), with terrain: river, camp, road, open ground, out-of-bounds.
2. **8-direction movement** on the grid (diagonals allowed) ✅.
3. **Morale matters more than kills.** Units rout before they are destroyed; routs can spread to adjacent friendly units.
4. **Flank and rear attacks get big bonuses** (based on the defender's facing).
5. **No command limit:** every unit can act each turn.
6. **Melee + ranged** ✅: most units fight in melee (adjacent cells); some units (light troops: velites, slingers) can also **attack at range** (range to be set, e.g. 2–3 cells).
7. **Combat resolution: formula + small random factor** ✅ (see 5.1).

### 5.1 Combat ✅

When unit A attacks unit B:

$$\text{losses}_B = k \cdot \frac{\text{attack}_A \times \text{bonus}}{\text{defense}_B} \times \varepsilon, \qquad \varepsilon \in [0.8,\ 1.2] \text{ (uniform random)}$$

- $k$: scaling constant in men (start with $k = 100$, tune by playtesting).
- **bonus**: product of modifiers. Start with: front ×1, **flank ×1.5**, **rear ×2**; terrain modifiers (hill, river) to be added.
- **The defender strikes back** in the same attack, using its own attack against the attacker's defense, **without** the flank/rear bonus (and with its own $\varepsilon$).
- **Morale**: each unit loses morale in proportion to the losses it takes; below a threshold it **routs**. Routs can spread to adjacent friendly units (see mechanic 2).
- Example: veterans (attack 8) hit a legion (defense 6) in the flank: $100 \times \frac{8 \times 1.5}{6} \times \varepsilon = 200\,\varepsilon$, so between 160 and 240 Roman losses.

## 6. Enemy AI (Rome)

- Simple: **advance and attack the nearest enemy unit**, with the mass pushing through the centre.
- Historically accurate: the Romans relied on weight in the centre.

## 7. Map, grid and visuals

Map images (the user holds the rights to all of them):

| File | Role |
|---|---|
| `assets/cannae_map_rotated.png` (1843×1741 px) | **Game background** ✅. The troop-free map rotated by 37° so the battle lines are horizontal. Corners filled with matching terrain texture. |
| `assets/cannae_map_clean.png` (1537×1023 px) | Original troop-free map (source of the rotated one). Not drawn in game. |
| `assets/cannae_map.png` (1233×718 px) | **Visual reference only**: intended look and historical deployment (Carthage purple crescent, Roman dark-red blocks, light troops as circles, generals as portraits). |

![Game background](assets/cannae_map_rotated.png)

![Visual reference](assets/cannae_map.png)

Notes: the river and roads fade out where the original map's edges were; the bottom-left camp has a small red unit drawn in it (decoration for now). The background can be replaced later by a better version without changing the code.

### 7.1 Grid: normal square grid on a rotated map ✅

The **map image is rotated** (once, offline), not the grid. In game the grid is a plain screen-aligned square grid:

$$x = O_x + i\,s, \qquad y = O_y + j\,s \qquad\qquad i = \left\lfloor \frac{x - O_x}{s} \right\rfloor, \qquad j = \left\lfloor \frac{y - O_y}{s} \right\rfloor$$

(with $x, y$ in **map/world coordinates**, i.e. after undoing the camera; see 7.3).

- Rotation used to make the background: θ = 37°, from the reference map's Roman line, from (470, 10) to (960, 380) px: $\theta = \arctan(370/490) \approx 37^\circ$.
- After rotation: Romans deploy at the **top**, Carthaginians at the **bottom**, the river on the **left** side.

### 7.2 Grid parameters (starting values, adjust visually)

- **Cell size s = 32 px**, origin $O = (0, 0)$.
- Map 1843×1741 px → **57 × 54 cells**.
- **8-direction movement** (diagonals allowed) ✅.
- Terrain per cell (river, camp, road, open ground, out-of-bounds) is stored in a hand-made **terrain table** (text file, one character per cell).
- **Debug overlay** (key toggle) drawing the grid and terrain on the map, to check alignment and paint the terrain table.

### 7.3 Window and camera

- **Windowed** game ✅ (e.g. 1280×800).
- The map is bigger than the window → **camera** (raylib `Camera2D`): scroll with arrow keys / mouse drag, zoom with the mouse wheel. Mouse clicks are converted to map coordinates with `GetScreenToWorld2D` before computing the cell.

### 7.4 Drawing

- `cannae_map_rotated.png` as background.
- Units: rectangles in team colours (Carthage = purple, Rome = dark red), drawn along the grid, turned to their **facing** (8 directions).
- Light troops: small circles.
- First prototype: **plain coloured shapes, no emblems**.

## 8. Tech

- **C + raylib** (Windows).
- Drawing primitives needed:
  ```c
  DrawTexture(map, 0, 0, WHITE);                           // background map
  DrawRectanglePro(rect, origin, angle, PURPLE);           // unit block, rotated
  DrawTexturePro(emblem, src, rect, origin, angle, WHITE); // emblem (later)
  DrawCircle(x, y, r, MAROON);                             // light troops
  ```
- Keep the code simple and readable: learning project, possibly the final project of the user's C course (only requirement: written in **C**).

## 9. Open questions

- [ ] Unit stat **values** per unit type.
- [ ] Exact unit split (proposed Rome ≈ 95 / Carthage ≈ 55) and men per unit.
- [ ] Ranged attacks: range, damage, and whether the target strikes back.
- [ ] Rout rules: morale threshold, where routed units flee, can they rally?
- [ ] Movement details: pass through friendly units? does turning cost movement? river/camp/road effects?
- [ ] Controls (proposed: click unit → click cell to move/attack → key to end turn).
- [ ] What generals do in game.
- [ ] Unit emblems: source (draw own / free CC0 assets).

## 10. Later (postponed on purpose)

- [ ] **Endings + post-battle decision** ("March on Rome?", rest and recruit, court the Italian allies). **Remind the user about this** once the battle works.
- [ ] **Victory levels** (marginal / decisive / total) based on Δ.
- [ ] **General portraits** (Hannibal, Varro, Paullus...).
- [ ] Unit emblems on the blocks.
