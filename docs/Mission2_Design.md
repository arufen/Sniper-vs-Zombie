# Mission 2: "Dead Signal" — story and level design

Dec 19, 2026 · first draft. Idea C (free move) from [PLAN.md](../PLAN.md) step 2. A separate level after the mission 1 win.
Assets: Kenney kits in `data/Game/Models/Stage2/` (City Kit Commercial, City Kit Industrial, Furniture Kit, Food Kit, all CC0).
Design approach: copy how the L4D2 team designed levels (not their maps): checkpoints, a director, pacing, crescendo events, one-way drops, a landmark, a finale.

## Story

1. **The crash (cutscene).** After the mission 1 rescue, the heli's fuel warning beeps. It crash-lands on the big flat roof of a shop building. The pilot doesn't make it. The sniper wakes up alone with the rifle. Fully solo: no NPCs spawn or follow.
2. **The heli radio is smashed.** The sniper needs another way to call for help.
3. **Find a radio.** In the security office inside the building there is a portable emergency radio (furniture kit `radio`). Its battery is dead and the whole block has no power. The sniper takes it along.
4. **Find power.** A note on the wall: *"Backup generator in the factory yard — no fuel."* The heli crashed for lack of fuel, and now fuel is the problem again.
5. **The fuel can.** Locked in one of the shipping containers in the factory yard. (Optional side containers: ammo, a medkit.)
6. **Start the generator = crescendo event.** The generator is loud and pulls every zombie nearby. Hold out on a high spot about 60 s while the radio charges.
7. **The call.** Support answers: *"Chopper inbound, 2 minutes. Get up high — the water tower."*
8. **Finale.** Hold out on the factory roof (waves from several sides), the **Stalker** arrives as the boss (the only zombie that can climb), then the heli shows up and the sniper makes a **final dash** up the water tower while the horde follows. Reach the heli = win.

Lose: the sniper dies.

## L4D2 design rules, used here

| L4D2 rule | What it means for us |
| --- | --- |
| **Checkpoints (safe rooms)** | 2 checkpoints split the level into 3 chapters: a closed room, no spawns inside, ammo + health, auto-save. If you die, you restart there, not from the crash |
| **AI Director** | A "Director-lite" on top of `ZombieSpawner`: spawn points placed around the map, only used when **out of the camera's view** and ahead of the player. Never spawn in sight |
| **Pacing: build-up → peak → relax** | The director tracks "stress" (damage taken, zombies close). High stress = stop spawning for a while (relax). Low = trickle of wandering zombies |
| **Crescendo event** | The player chooses when to start the horde: the generator. Before it, they can look around, pick a high spot and get ammo |
| **One-way drops** | Drop-downs you can't climb back (roof → yard). No backtracking, a clear feeling of moving forward |
| **Landmark** | The factory chimney with a red blinking light, seen from the crash roof at the start. The player always knows where the goal is |
| **Light guides the eye** | Lit doors/ledges = the way. Wrong paths are dark or blocked (fences, cars, debris) |
| **Environmental storytelling** | Graffiti from earlier survivors: *"NO WAY DOWN"*, *"GENERATOR → FACTORY"*, arrows. Tells the story without cutscenes |
| **The Witch: a threat you avoid** | Sniper version: **noise**. Every rifle shot alerts zombies in a radius. A car with an alarm in the street: hit it and a horde comes. Every shot is a choice |
| **Finale = call → hold → escape** | Generator + call → 2 min hold with waves + Stalker → final dash to the heli |
| **Playtest and measure** | Log where the player dies and how long each chapter takes, then fix the hard spots |

## Core rule: high = safe, ground = danger

- Normal zombies **cannot climb**. Roofs and container tops are safe sniping spots; the ground is dangerous.
- So it stays a sniper game with free movement: run and parkour between high spots, shoot down.
- Up close a sniper rifle is bad. Proposal: a **shove** (push zombies back, like L4D2) instead of a new gun. *Open decision.*

## Level layout (top view, one-way path)

```
 CHAPTER 1: CRASH                  CHAPTER 2: BLACKOUT                    CHAPTER 3: LAST SIGNAL (finale)
 [A] CRASH ROOF ──fire escape──>   [C] ROOFTOP RUN ──one-way drop──>      [E] GENERATOR (crescendo)
  big flat roof, burning heli       3 roofs, planks over gaps              hold 60 s on a high spot
            │                       snipe the street, car alarm                     │
            ▼                                    │                                   ▼
 [B] SHOP + OFFICE (inside)        [D] FACTORY YARD                       [F] FACTORY ROOF + WATER TOWER
  radio found (dead)                containers, tanks, fuel can            2 min hold, Stalker, heli,
  ✚ CHECKPOINT 1 (security office)  ✚ CHECKPOINT 2 (control room)          final dash up the tower
```

| Area | Kenney pieces | What happens / what the player learns |
| --- | --- | --- |
| A Crash roof | `low-detail-building-wide-a/b` (made wider for the heli) + heli model + fire effect | Walk, jump over debris. The chimney landmark is visible. No zombies yet (calm start) |
| B Shop / office | `wall*`, `doorway*`, `stairs`, shelves, `kitchenFridge`, food kit, `radio` | Climb shelves/boxes, first indoor zombie, shove. Ends in checkpoint 1 |
| C Rooftop run | commercial `building-*`, `detail-awning`, `detail-overhang`, planks (Blender boxes) | Gap jumps + mantle. Snipe zombies in the street; the car alarm trap. One-way drop at the end |
| D Factory yard | `shipping-container-a/b/c`, `detail-tank*`, industrial `building-*` | Container tops = safe route. Find the fuel can. Ends in checkpoint 2 |
| E Generator | `detail-tank-large` as the generator, `chimney-*` | Crescendo: choose a high spot, hold 60 s |
| F Finale | `water-tower`, `chimney-large`, factory roof | 2 min hold from several sides, Stalker boss, heli, final dash |

Missing pieces to make in Blender as simple boxes: planks, ladders, fences/barricades, AC units, debris, the generator (if the tank doesn't read well), checkpoint doors.

## Pacing curve (how the tension should feel)

```
tension
  ▲                                                          ████ finale
  │                                      ███ generator      ██████
  │                   ██ street         █████              ████████
  │        █ first   ████              ███████    relax   ██████████
  │ calm   ███ zombie█████   checkpoint ████████   ▁▁▁   ████████████
  └──A───────B────────C─────────D──────────E────────────────F──────▶ time
```

## Size

3 chapters, 5-6 areas, about 10-15 minutes of play. Small enough for the 2027-01-31 deadline.

## Open decisions

- [ ] Shove, or rifle only?
- [ ] Noise system (shots alert zombies) + car alarm: yes?
- [ ] Fuel side quest, generator crescendo, Stalker as final boss: OK?
- [ ] Fall damage?
- [ ] How mission 2 starts: straight after the mission 1 win, or from a mission select in the main menu?
