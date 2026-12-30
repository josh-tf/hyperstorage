<!-- ficsit.app listing for Hyperstorage. Short description (max 128 characters):
Containers in eight sizes and eight fluid tanks, with rules for every port: sort, filter, limit, overflow and batches.
GitHub repo description:
Unofficial Satisfactory mod: storage containers in eight sizes and eight fluid tanks, with rules for every port.
-->
<img alt="Hyperstorage" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/banner.png" width="860">

**Rules for every port.**

Storage containers in eight sizes, from half a container to an Item Silo that holds a million of one item. Each can sort, filter and limit what goes through it. And eight fluid tanks, up to 50,000 m³, with a rule for every pipe.

## Get started

1. Build a container. They unlock with the game's own: the containers with the **Industrial Storage Container** (Tier 4), the tanks with the **Industrial Fluid Buffer** (Tier 5). Both are in the build menu's **Hyperstorage Containers** and **Hyperstorage Tanks** sections, after the game's **Storage**.
2. Connect belts as usual. Without rules it works as the game's do.
3. Use the container (the interact key) and press **Rules**. A tank opens its rules straight away.

<img alt="Half, Standard, Tall, Double and Vault, to scale" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/lineup-standard.png" width="860">

<img alt="Splitter Vault, Collector Vault and Item Silo, to scale" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/lineup-specialty.png" width="860">

| Container | Size (m) | Belts in / out | Holds |
| --- | --- | --- | --- |
| Half | 5 x 5 x 4 | 1 / 1 | 24 stacks |
| Standard | 5 x 10 x 4 | 1 / 1 | 48 stacks |
| Tall | 5 x 10 x 8 | 2 / 2 | 96 stacks |
| Double | 10 x 10 x 4 | 2 / 2 | 96 stacks |
| Vault | 10 x 10 x 8 | 4 / 4 | 200 stacks |
| Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 stacks |
| Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 stacks |
| Item Silo | 10 x 10 x 16 | 2 / 2 | 1,000,000 of one item |

The game's Storage Container holds 24 stacks and its Industrial one 48. Every size also has a **side port**, one more output that gives Leftovers until you change it.

<img alt="A Silo in the game, beside a Vault, a Splitter Vault and the game's own containers" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/containers.jpg" width="860">

## Rules

<img alt="The rules window of a Vault, set up as a sorter" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/rules.png" width="860">

| Rule | Choices |
| --- | --- |
| What it keeps | **Anything**, **Only these**, **All but these**, or **What the outputs give**. Up to 12 items |
| At most, of each item | a limit, so one item can't fill the container |
| What each output gives | **Anything**, **Only these**, **Leftovers** or **Off** |
| Leave in here | how many of each item that output leaves for you to grab |
| Inputs | on or off |

- **Leftovers** are what the container doesn't keep or has no room for. If no Leftovers output has a belt, they stop the belt they came on, as a full container does in the game.
- **Start from** fills the rules in: **Normal**, **One item** (the first that arrives), **Sorter** (an item for each output) or **Overflow** (fills up, then passes on).
- **Copy** and **Paste** carry rules between containers, other sizes too.
- **Port lights** show the rule: white for anything, cyan for chosen items, amber for Leftovers, dark for off.
- **Items you put in by hand** follow the same rules. Changing them never removes what is already stored.

## Fluid tanks

<img alt="The eight fluid tanks, to scale" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/lineup-tanks.png" width="860">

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

Build a Small Tank, Large Tank, Fluid Silo or Multi Tank on top of another of its kind, and a support frame appears under it. Each tank keeps its own pipes and rules.

| Port | Choices |
| --- | --- |
| Input | **Always**, **Up to a level** or **Off** |
| Output | **Always**, **Above a level**, **In batches** (from one level down to another) or **Off** |

- **Start from** fills the rules in: **Normal**, **Overflow** (the last output gives only what is over 95%), **Reserve** (stops at half; with more than one output, output 1 can still use the rest), **Byproduct first** (the last input tops up to 30%) or **Batches** (gives from 80% down to 20%).
- **Any fluid** / **Only ...** keeps a tank to the fluid that is in it, so it refuses others when it is empty too.
- **Empty** throws away what is in the tank, or in the tank and its pipes. To change fluid, empty both: what stays in the pipe runs back in. Emptying the pipes also empties everything else on them.
- **Lift** is how high the outputs push without a pump.
- **Port lights** show the rule: white for always, amber above a level, cyan for up to a level or batches, dark for off. The bars show how full the tank is, in the fluid's colour.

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
- Beta: the rules are checked on a dedicated server by the mod's own tests, but playing on one with other players hasn't been tried yet.

The mod follows your game's language: English and 12 more, AI-translated. [Fixes are welcome](https://github.com/josh-tf/hyperstorage#help-translate).

## Before you uninstall

Empty and dismantle your containers and tanks first. They go with the mod, and so does what is in them.

## Good to have

Use the same mod version on the server and every client. Beta: keep a backup of your saves.

[Source](https://github.com/josh-tf/hyperstorage) · [Report a problem](https://github.com/josh-tf/hyperstorage/issues)
