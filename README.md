# Hyperstorage

![Hyperstorage](docs/media/banner.png)

An unofficial [Satisfactory](https://www.satisfactorygame.com/) mod: additional storage options with advanced rules. Containers in eight sizes: what each one keeps, what each output gives, and where everything else goes. And eight fluid tanks, with a rule for every pipe.

Built for Satisfactory 1.2.6 (CL520140) with SML 3.12.1. Windows client, plus Windows and Linux dedicated servers. In beta.

## Get started

1. Build a container. They unlock with the game's own: the containers with the **Industrial Storage Container** (Tier 4), the tanks with the **Industrial Fluid Buffer** (Tier 5). Both are in the build menu's **Hyperstorage Containers** and **Hyperstorage Tanks** sections, after the game's **Storage**. Prefer them in one place? Pause menu > **Mods** > **Hyperstorage** > **Show in the Hyper build menu tab** moves them to their own **Hyper** tab, shared with the other Hyper mods when installed.
2. Connect belts as usual. Without rules it works as the game's do.
3. Use the container (the interact key) and press **Rules**. A tank opens its rules straight away.

![A Silo in the game with 578,019 copper ingots in it, beside a Vault, a Splitter Vault and the game's own containers](docs/media/containers.jpg)

## The containers

Every size also has a **side port**, one more output that gives Leftovers until you change it. The bars on the outside show how full a container is.

### Standard containers

![Half, Standard, Tall, Double and Vault, to scale](docs/media/lineup-standard.png)

| Container | Size (m) | Belts in / out | Holds | Good for |
| --- | --- | --- | --- | --- |
| Half | 5 x 5 x 4 | 1 / 1 | 24 stacks | Tight spots: as much as the game's Storage Container, in half its length |
| Standard | 5 x 10 x 4 | 1 / 1 | 48 stacks | Twice the game's Storage Container, in the same space |
| Tall | 5 x 10 x 8 | 2 / 2 | 96 stacks | Twice the Industrial Storage Container, in the same space |
| Double | 10 x 10 x 4 | 2 / 2 | 96 stacks | As much as the Tall, but low and wide, with its belts side by side |
| Vault | 10 x 10 x 8 | 4 / 4 | 200 stacks | The most belts. Leave the ones you don't need unconnected |

### Specialty containers

![Splitter Vault, Collector Vault and Item Silo, to scale](docs/media/lineup-specialty.png)

| Container | Size (m) | Belts in / out | Holds | Good for |
| --- | --- | --- | --- | --- |
| Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 stacks | Sorting a mixed belt, an item for each output |
| Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 stacks | Bringing several lines together |
| Item Silo | 10 x 10 x 16 | 2 / 2 | 1,000,000 of one item | A deep buffer. Anything else that arrives is Leftovers |

### Stacking

![A Silo on its own, under a Vault and under another Silo, with the support frame](docs/media/stacking.png)

Stack a container on a Silo and a support frame appears under it by itself, as wide as the Silo's base and in the Silo's paint. Take the container away and the frame goes too.

## Rules

![The rules window of a Vault, set up as a sorter](docs/media/rules.png)

A new container keeps anything and gives anything, as the game's do. Change only what you need, then press **Save**.

### What it keeps

| Choice | What it does |
| --- | --- |
| **Anything** | Keeps every item, until it is full |
| **Only these** | Keeps the items you pick, up to 12. Pick none and it keeps to the first item that arrives |
| **All but these** | Keeps everything except the items you pick, up to 12 |
| **What the outputs give** | Keeps what its outputs are set to give, so there is no second list to fill in |

**At most, of each item** sets a limit for each item, so one can't fill the container and shut out the rest. Whatever is over it becomes Leftovers.

### What each output gives

Every output has its own rule, the side port too.

| Choice | What it does | Port light |
| --- | --- | --- |
| **Anything** | Gives whatever is stored | White |
| **Only these** | Gives the items you pick, up to 12 | Cyan |
| **Leftovers** | Gives what the container turned away, never what it stored | Amber |
| **Off** | Gives nothing | Dark |

**Leave in here** holds back that many of each item, so there is always some for you to grab. It is for outputs set to Anything or Only these.

### Leftovers and the side port

Leftovers are items the container doesn't keep, has enough of, or has no room for. They leave by any output set to Leftovers, which is the side port until you change it.

Connecting a belt there is the switch. Without one, an item that is turned away stops its belt, as at a full container in the game.

### Inputs

Turn an input **off** to stop taking from its belt without removing it.

### Start from

Four sets of rules to begin with. Each one replaces the rules in the window, and you can change them before you save.

| Set | What it sets up |
| --- | --- |
| **Normal** | Keeps and gives anything, as a new container |
| **One item** | Keeps only the first item that arrives |
| **Sorter** | An item for each output, taken from what is already inside. Keeps at most 1,000 of each |
| **Overflow** | Fills up, then passes everything else on through its outputs. What it stored stays for you |

### Also in the window

- **Copy** and **Paste** carry rules from one container to another, also between sizes.
- The line at the top says how full the container is, or why a belt has stopped.
- Items you put in by hand follow what the container keeps. Changing the rules never removes what is already stored.

## The fluid tanks

![The eight fluid tanks, to scale](docs/media/lineup-tanks.png)

| Tank | Size (m) | Pipes in / out | Holds | Takes | Lifts to |
| --- | --- | --- | --- | --- | --- |
| Small Tank | 5 x 5 x 6.5 | 1 / 1 | 400 m³ | any fluid | 10 m |
| Large Tank | 10 x 10 x 12.5 | 2 / 2 | 5,000 m³ | any fluid | 12 m |
| Fluid Silo | 16 x 16 x 24 | 2 / 3 | 50,000 m³ | any fluid | 20 m |
| Multi Tank | 12 x 12 x 12 | 4 / 4 | 4 x 1,250 m³ | any fluid, one in each | 12 m |
| Oil Silo | 16 x 16 x 10 | 2 / 3 | 25,000 m³ | Crude Oil or Heavy Oil Residue | 10 m |
| Fuel Silo | 9.5 x 16 x 10 | 2 / 2 | 12,000 m³ | the five fuels | 10 m |
| Water Tower | 12 x 12 x 24 | 1 / 3 | 10,000 m³ | Water | 40 m |
| Gas Tank | 12 x 12 x 14 | 1 / 3 | 10,000 m³ | Nitrogen Gas | 10 m |

The game's Fluid Buffer holds 400 m³ and its Industrial one 2,400.

### Stacking tanks

![A Small Tank, Large Tank, Fluid Silo and Multi Tank, each on another of its kind with a support frame between them](docs/media/stacking-tanks.png)

Build a Small Tank, Large Tank, Fluid Silo or Multi Tank on top of another of its kind, and the same support frame appears under it. Each tank keeps its own pipes and rules.

### Tank rules

Every pipe has its own rule. A port passes as much as the pipe on it, so faster pipes such as [Hyperpipes](https://github.com/josh-tf/hyperpipes) work at full speed.

| Port | Choices |
| --- | --- |
| Input | **Always**, **Up to a level** or **Off** |
| Output | **Always**, **Above a level**, **In batches** (from one level down to another) or **Off** |

- **Start from** fills the rules in: **Normal**, **Overflow** (the last output gives only what is over 95%), **Reserve** (stops at half; with more than one output, output 1 can still use the rest), **Byproduct first** (the last input tops up to 30%) or **Batches** (gives from 80% down to 20%).
- **Any fluid** / **Only ...** keeps a tank to the fluid that is in it, so it refuses others when it is empty too.
- **Empty** throws away what is in the tank, or in the tank and its pipes. To change fluid, empty both: what stays in the pipe runs back in. Emptying the pipes also empties everything else on them.
- **Lift** is how high the outputs push without a pump.
- **Port lights** show the rule: white for always, amber above a level, cyan for up to a level or batches, dark for off. The bars show how full the tank is, in the fluid's colour.

## Things to build with it

**Sort a mixed belt**
1. Build a Splitter Vault, connect the mixed belt, and start from **Sorter**.
2. Pick an item for each of the four outputs.
3. Connect the side port to the next sorter or an AWESOME Sink. It takes every other item, and anything over the limit.

**A stock for building that never blocks**
1. Keep **Anything**, with **At most** set to 500.
2. Turn the outputs **Off**.
3. Connect the side port to an AWESOME Sink. You always have up to 500 of each item, and the belt keeps moving.

**Clean up a belt with stray items**
1. Keep **Only these**, with the item that belongs there.
2. Connect the output to your machines and the side port to a sink.

**Keep some back from the factory**
1. Set the output to **Anything**, with **Leave in here** at 200.
2. Your machines get the rest, and 200 of each item stay for you.

**Fill up on the way past**
1. Put a container in the middle of a belt line and start from **Overflow**.
2. It fills first, then everything carries on down the line.

## Costs

| Container | Cost |
| --- | --- |
| Half | 8 Steel Beam, 8 Steel Pipe |
| Standard | 15 Steel Beam, 15 Steel Pipe |
| Tall, Double | 30 Steel Beam, 30 Steel Pipe |
| Vault, Splitter Vault, Collector Vault | 60 Steel Beam, 60 Steel Pipe, 40 Concrete |
| Item Silo | 150 Steel Beam, 100 Steel Pipe, 100 Concrete |
| Small Tank | 10 Steel Beam, 10 Steel Pipe, 5 Copper Sheet |
| Large Tank | 40 Steel Beam, 40 Steel Pipe, 30 Copper Sheet |
| Fluid Silo | 200 Steel Beam, 150 Steel Pipe, 150 Copper Sheet |
| Multi Tank | 60 Steel Beam, 60 Steel Pipe, 40 Copper Sheet |
| Oil Silo | 120 Steel Beam, 80 Steel Pipe, 80 Copper Sheet |
| Water Tower | 80 Steel Beam, 80 Steel Pipe, 40 Copper Sheet |
| Fuel Silo, Gas Tank | 80 Steel Beam, 60 Steel Pipe, 50 Copper Sheet |

There is nothing extra to research: the containers unlock with the game's Industrial Storage Container and the tanks with its Industrial Fluid Buffer. Saves from version 0.4.2 or earlier keep everything unlocked. Costs may change in a later version.

## Good to know

- One item waiting at the front of a belt holds up the ones behind it. If Leftovers is blocked, connect a belt to the side port or make room on it.
- An output set to Anything gives what lies first in the container. It doesn't mix items evenly.
- Beta: the rules are checked on a dedicated server by the mod's own tests, but playing on one with other players hasn't been tried yet.

## Before you uninstall

Empty and dismantle your containers and tanks first. They go with the mod, and so does what is in them.

[Report a problem](https://github.com/josh-tf/hyperstorage/issues)

Use the same mod version on host and clients, and keep a backup of saves you test with.

## Works with

None of these are needed, but they work well together:

- **[Hypermonitors](https://github.com/josh-tf/hypermonitors)**: monitors read every container, silo and fluid tank: what is in it, how full it is, and the time until it is full or empty.
- **[Hyperdepot](https://github.com/josh-tf/hyperdepot)**: builds, crafts and researches straight from your containers, and its upload key empties them into the Dimensional Depot. Fluid tanks are not included.
- **[Hyperpipes](https://github.com/josh-tf/hyperpipes)**: each tank port passes as much as the pipe on it, so faster pipes work at full speed.

## Help translate

Hyperstorage follows your game's language: English and 12 more. They are machine translations, so corrections are welcome. See [translations](translations/README.md).

## See also

Hyperstorage is part of **[the Hyper series](https://github.com/josh-tf/hyper-series)**. That page shows all the mods and how they work together.

- **[Hyperbelt](https://ficsit.app/mod/Hyperbelt)** ([GitHub](https://github.com/josh-tf/hyperbelt)): six tiers of belt and lift plus the Flux, up to 240,000 items a minute.
- **[Hyperpipes](https://ficsit.app/mod/Hyperpipes)** ([GitHub](https://github.com/josh-tf/hyperpipes)): six tiers of pipe plus the Flux, up to 60,000 m³ of fluid a minute.
- **[Hypermachines](https://ficsit.app/mod/Hypermachines)** ([GitHub](https://github.com/josh-tf/hypermachines)): every production machine, extractor and generator in six tiers plus the Flux, up to 240,000 items a minute.
- **[Hyperdepot](https://ficsit.app/mod/Hyperdepot)** ([GitHub](https://github.com/josh-tf/hyperdepot)): more out of the Dimensional Depot, with belts in and out of it, one-key upload and restock.
- **[Hyperdrones](https://github.com/josh-tf/hyperdrones)**: drone ports and drones in six tiers plus the Flux, and routes with many stops.
- **[Hypermonitors](https://github.com/josh-tf/hypermonitors)**: monitors for belts, pipes, machines, storage and power, and screens that list them all.
- **[Teleport Logistics](https://ficsit.app/mod/TeleportLogistics)** ([GitHub](https://github.com/josh-tf/teleport-logistics)): send items and fluids between distant factories, and travel between your outposts.
- **[Hypertweaks](https://ficsit.app/mod/Hypertweaks)** ([GitHub](https://github.com/josh-tf/hypertweaks)): 27 quality of life settings, all off until you change one.
- **[Hyperspawner](https://ficsit.app/mod/Hyperspawner)** ([GitHub](https://github.com/josh-tf/hyperspawner)): item and fluid spawners and sinks, for testing.

## Development

```sh
bash scripts/build.sh
```

It needs the Satisfactory modding toolchain and makes the release zips in `dist/`.

`scripts/self-test.sh` builds a version for the Linux dedicated server, into `out/Hyperstorage`, that checks the mod in the game. It takes its content from the last full build, so run `scripts/build.sh` first. Never ship that build.

1. Copy `out/Hyperstorage` into the server's `FactoryGame/Mods`, turn off the server's auto-pause and start a new game. Never use a save you care about.
2. Soon after the world loads, the server's log has `SELFTEST pass` and `FAIL` lines, then `SELFTEST done` with the totals.

[How it works](docs/design.md) · [Models and icons](docs/models.md) · [Translations](translations/README.md)

## Credits

The models are made for this mod and use the game's own materials. Satisfactory and FICSIT belong to Coffee Stain.

[MIT](LICENSE)
