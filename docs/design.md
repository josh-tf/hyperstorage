# Hyperstorage: design

Storage in more sizes and shapes, with rules for what goes in and where it comes out.

## What is new next to other mods
Huge Storage, Mega storage container and others already add slots; Special Containers adds shapes, FIFO and up/down
inputs. None of their listings mentions rules per port. **The rules are the reason to install this one**; sizes come second.

## Throughput (measured 2026-12-26)
Vanilla containers with extra ports and slots, Hyperbelt Flux belts at 240,000 a minute each, dedicated server at 30 fps, 8 s a
case (`research/throughput.patch`, on Hyperbelt's self-test).

| Case | In | Out | Server time a frame, belts included |
| --- | --- | --- | --- |
| One belt, no container between | 240,000 | 240,000 | 0.7 ms |
| 24 slots, 1 in / 1 out | 240,000 | 240,000 | 0.9 ms |
| 48 slots, 4 in / 4 out | 960,000 | 960,000 | 3.5 ms |
| 500 slots, 4 in / 4 out | 960,000 | 960,000 | 3.8 ms |
| 500 slots, 1 in / 4 out | 240,000 | 240,000 | 1.5 ms |
| 500 slots, 300 of them full, filling | 240,000 | | 0.8 ms |
| 2,000 slots, 1,800 of them full, filling | 240,000 | | 2.7 ms |

- A container is never the bottleneck, so there are no speed tiers. What fast belts need is depth: 24 slots of plates (4,800)
  fill in 2.4 s at 120,000 a minute.
- Many full slots cost time, as the game looks through them for room. **At most 500 slots a building**; more goes in a Silo.
- 4 in / 1 out and 4 in / 0 out filled the box during the test, so their rates say nothing.
- Not measured: our own rules code (step 1 of the build order repeats this with rules on), and the window with 200 slots on a client.

## Sizes
All on the vanilla container's 5 x 10 m footprint, halved or multiplied, so they line up with vanilla ones. Vanilla
clearance is 5 x 11 m; ports are at its two ends, at 1 m and 5 m up.

| Name | W x L x H (m) | In / out | Slots | Vanilla equivalent |
| --- | --- | --- | --- | --- |
| Half | 5 x 5 x 4 | 1 / 1 | 24 | same slots in half the space |
| Standard | 5 x 10 x 4 | 1 / 1 | 48 | Storage Container, 24 slots |
| Tall | 5 x 10 x 8 | 2 / 2 | 96 | Industrial, 48 slots |
| Double | 10 x 10 x 4 | 2 / 2 | 96 | two containers side by side |
| Vault | 10 x 10 x 8 | 4 / 4 | 200 | two Industrials side by side |
| Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 | |
| Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 | |
| Item Silo | 10 x 10 x 16 | 2 / 2 | one item, 1,000,000 | |

**Every size also has a reject port**: one more output, on the floor in the middle of the +X side, not
counted in the table. It is set to Leftovers from the start, so even the 1 / 1 sizes can turn items away. Like any output it can
be given another rule, and then it is simply a spare port. It is flush with the wall, so containers still stand side by side; its belt
needs room on that side. Its name in saves is `Reject0`.

Same-footprint sizes swap in place by building over them, as Hypermachines' tiers do. The contents move over; the swap is
refused if they don't fit. Unused ports need no belt, so the 4 / 4 Vault covers most combinations.

## Rules
Set in the container's window. A new container has none and behaves as vanilla.

**Container: what it keeps**
- *Anything* (default), *only these items*, *all but these items*, or *what the outputs give*. Up to 12 items.
  *Only these items* with an empty list takes the first item that arrives, and keeps to it.
- *Keep at most N of each item* (optional). Without it, one item can fill the box and block the rest.
- A new container keeps anything, so its reject port only gives items once the box is full.

**Anything it doesn't keep** (wrong item, over N, or no room)
- It leaves by the outputs set to Leftovers: the reject port, unless changed. With no belt on any of those, the item stays on its
  belt and stops it, as vanilla. So there is no switch for this: connecting the reject port is the switch.

**Each output**
- *Anything stored* (default), *only these items*, *Leftovers*, or *off*.
- *Leave N of each in the box* (optional): a reserve for the player to grab.

**Each input**
- *On* (default) or *off*.

Presets fill these in: **Normal**, **One item** (takes the first item that arrives), **Sorter** (one item per output, the rest
to Leftovers), **Overflow** (fill up, then pass on).

Examples:
- *Only screws, others out:* keep only Screw; everything else to Leftovers; the output gives screws, the reject port the rest.
- *Mall box:* keep at most 500 of each; the reject port to a sink.
- *Sort a mixed belt:* Splitter Vault, four outputs with an item each, the rest by the reject port.

Left out for now: rate limits per output, conditions between containers, deleting items. Add when someone asks.

### Behaviour that needs care
- Items wait on the belt in order. If Leftovers is blocked, a leftover item at the front stops that input, even if the
  next item would be kept. The window says "Leftovers is blocked".
- When something is turned away and no Leftovers output has a belt, the window says so.
- Items put in by hand follow the keep list too. Changing the list never removes what is already stored.
- Leftovers in transit are saved, and refunded when the container is dismantled.

## How it works in code
- One class, `AHyperstorageContainer : AFGBuildableStorage`; each size is a C++ child that calls `Shape` with its model, slots and ports.
- Inputs: override `Factory_CollectInput_Implementation`; peek at each input, then store it, pass it on or leave it.
- Outputs: ports are set to forward to the building (`SetForwardPeekAndGrabToBuildable`), then
  `Factory_PeekOutput` / `Factory_GrabOutput` pick the item by that port's rule. Both must agree on the item.
- Leftovers wait in a list of their own, in order, up to 200 for each input. A blueprint of a container leaves them out.
- By hand: the inventory's own `mItemFilter`.
- Rules are `SaveGame` and replicated; the server clamps what clients send. Copy and paste through the game's clipboard.
- Belts pull on worker threads, so the grab path takes a lock per container, never held while calling another building.
- Silo: one slot of a set size (`AddArbitrarySlotSize`), as Hypermachines' slots. The game takes a slot with exactly one normal stack
  for full, whatever its size, when that stack came from a player (`FInventoryItem::CachedStackSize`); `Allows` clears that.
- Hypermonitors reads `AFGBuildableStorage` and Hyperdepot spends from it, so both should work with these. Check both.
- Window: a Rules button in the vanilla container window (put in its `StoragePanel` canvas) opens ours. It edits a copy until Save.

## Models
All our own, none of the game's meshes. How to rebuild them: [models.md](models.md).

### Style: C Vault
| Style | Look | For | Against |
| --- | --- | --- | --- |
| A Crate | ribbed freight container in a steel frame | closest to vanilla | easily mistaken for it |
| B Rack | open shelves, boxes showing | most different | most geometry; the boxes never match what is stored |
| **C Vault** | chamfered armoured shell, steel bands, fill gauges | shows how full it is from outside; matches the Silo; least geometry | furthest from the look of vanilla storage |

The Silo is a round tank on a square base in every style.

### One kit, eight buildings
Made in Blender by script from `tools/blender-parts`, like the other mods. Parts: end wall, bay (shell + gauge), band, base, port,
silo tank. A size is a row in a table: width, bays, height, ports. A ninth size would be one more row.

- **Paint:** shell and end walls take the player's primary colour, base the secondary. Bands and ports stay steel.
- **Port light = its rule.** White: anything. Cyan: chosen items. Amber: Leftovers. Dark: off. Inputs and outputs also differ by shape
  (an arrow over the port), so colour is never the only sign.
- **Details:** the game's own decal and panel sheets, as its buildings wear them. Two triangles a detail.
- **Fill gauge.** One glowing bar per bay, a separate mesh scaled to the fill. The server sends fill as one byte, only when it changes
  by a step (1/20), so a busy container costs next to nothing.
- **Triangles** at full detail: Half 9,600, Standard 16,900, Tall 26,700, Double 28,400, Splitter and Collector 39,100, Vault 42,700, Silo 50,400
  (vanilla container 18,239, Industrial 27,719). `assets/lods/` has two simpler models of each
  (small parts left out whole, bevels melted), because Unreal's own reducer bends the port frames. Remake them after changing a model:
  the satisfactory folder's `tools/blender-parts/lods.py`, with `PRINTS=1`; trim the Vault if the game test shows a cost.

### Fixed by the game
- Ports at the vanilla spots: 1 m and 5 m up, 4 m from the middle; on 10 m wide sizes 2 m either side of the middle. To the side always whole metres, as the grid is 1 m (tanks too).
- Flat top and a stacking height that matches vanilla's 4 m and 8 m, so they stack with vanilla containers.
- Nothing wider than the footprint: two side by side must not overlap.
- Collision follows what shows (`boxes` in make-models.py, `solid` in tanks.py: also collars, ladders, wall pipes and gauges): monitors are placed on it, and sink in or tilt where it is off.

### Where sizes differ
- One port on a wide end (Splitter, Collector) is in the middle, under a raised sign: one line to four arrows, or four into one.
- The Half's side port takes its whole +X side, so its gauge is on the other side only.
- The Silo is the Double's base with a tank on it; its gauges are on the tank, on the four diagonals.
- Stacked, a Silo shows a square support frame on eight arms (`SiloRing`), so that the wide base above stands on something as wide. Alone it has none.
- The Small, Large, Silo and Multi tanks stack on their own kind (`AHyperstorageTankHologram`: the game's own stacking knows only its own storage and buffers), and wear a
  frame the same way (`Tank...Frame`, `FRAMES` in `tanks.py`, `ShowFrame` for both). The Oil Silo's stair is in the way of one, and the other three have round tops.
- Fluid tanks: the Small, Large, Silo and Multi have ribs outside the wall (`RIBS` in `tanks.py`, also their collision). The factory sheet's
  yellow (`amber`) is a lamp in the game, so `matte()` moves their handrails to the yellow of the sheet of signs.

## Fluid tanks
Rules for each pipe port, which no buffer in the game has. Pipes meet at the vanilla height, 1.75 m up, at the edge of the footprint.

| Name | W x L x H (m) | In / out | Holds (m³) | Takes | Lifts (m) |
| --- | --- | --- | --- | --- | --- |
| Small Tank | 5 x 5 x 6.5 | 1 / 1 | 400 | any | 10 |
| Large Tank | 10 x 10 x 12.5 | 2 / 2 | 5,000 | any | 12 |
| Fluid Silo | 16 x 16 x 24 | 2 / 3 | 50,000 | any | 20 |
| Multi Tank | 12 x 12 x 12 | 4 / 4 | 4 x 1,250 | any, one in each | 12 |
| Oil Silo | 16 x 16 x 10 | 2 / 3 | 25,000 | Crude Oil, Heavy Oil Residue | 10 |
| Fuel Silo | 9.5 x 16 x 10 | 2 / 2 | 12,000 | the five fuels | 10 |
| Water Tower | 12 x 12 x 24 | 1 / 3 | 10,000 | Water | 40 |
| Gas Tank | 12 x 12 x 14 | 1 / 3 | 10,000 | Nitrogen Gas | 10 |

- **Inputs:** always, up to a level, or off. **Outputs:** always, above a level, in batches (from one level down to another), or off.
- **Each tank** can be kept to the fluid that is in it, so it refuses others when it is empty too. *Empty* asks whether to throw away what is in the tank only, or in its
  pipes too (the game's own network flush, so other buffers on those pipes as well). Without that the rest in the pipe runs back in and keeps the old fluid.
- **Presets:** Normal, Overflow (last output from 95%), Reserve (half is kept for output 1), Byproduct first (last input tops up to 30%), Batches (80% to 20%).
- **Lights:** white always, amber above a level, cyan up to a level or batches, dark off. Gauges and bands take the fluid's own colour in the game, lifted where it is
  nearly black (crude oil), with the light material's strength at 1: at the game's 3 every fluid washes out.
- **In code:** `AHyperstorageTank : AFGBuildableFactory`. The game gives a building one fluid box for all its pipes, so each port
  (`UHyperstoragePipePort`) is a fluid integrant of its own on its own network, and the tank moves fluid between them. A port passes as much as the
  pipe on it, so faster pipe tiers work. How that was tested, and its limits: [../research/fluids.md](../research/fluids.md).
- `GetTankReading` is for other mods, found by name: Hypermonitors reads tanks with it.
- A blueprint of a tank brings its rules and no fluid.

## Unlocks and cost
Containers unlock with the vanilla Industrial Storage Container (Tier 4), tanks with the Industrial Fluid Buffer (Tier 5), as asked in
issue 17. The server watches the two vanilla recipes, not the milestones, so a mod or ContentLib patch that moves them moves ours. Saves
that got everything from the start (up to 0.4.2) keep it. Vanilla costs for scale: 10 Iron Plate +
10 Iron Rod, and 20 Steel Beam + 20 Steel Pipe. These should be affordable mid-game, not Hyperbelt prices, since they are
useful on vanilla belts too.

## State
Containers and fluid tanks: working in the game (2026-12-28). The self-test also passes every port, rule and a save and load on a dedicated
server.

To do:
- A client on a server: not tried yet.
- Final costs. For now they are first guesses.
