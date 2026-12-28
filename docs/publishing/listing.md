<!-- ficsit.app listing for Hyperstorage. Short description (max 128 characters):
Storage in eight sizes with rules per port: what each container keeps, what each output gives, and where the rest goes.
GitHub repo description:
Unofficial Satisfactory mod: storage containers in eight sizes, with rules for what each one keeps, what each output gives and where the rest goes.
-->
<img alt="Hyperstorage" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/banner.png" width="860">

**Rules for every port.**

Storage containers in eight sizes, from half a container to a Silo that holds a million of one item. Each can sort, filter and limit what goes through it.

## Get started

1. Build a container. They are beside the game's Industrial Storage Container in the build menu, unlocked from the start.
2. Connect belts as usual. Without rules it works as the game's do.
3. Use the container (the interact key) and press **Rules**.

<img alt="Half, Standard, Tall, Double and Vault, to scale" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/lineup-standard.png" width="860">

<img alt="Splitter Vault, Collector Vault and Silo, to scale" src="https://raw.githubusercontent.com/josh-tf/hyperstorage/main/docs/media/lineup-specialty.png" width="860">

| Container | Size (m) | Belts in / out | Holds |
| --- | --- | --- | --- |
| Half | 5 x 5 x 4 | 1 / 1 | 24 stacks |
| Standard | 5 x 10 x 4 | 1 / 1 | 48 stacks |
| Tall | 5 x 10 x 8 | 2 / 2 | 96 stacks |
| Double | 10 x 10 x 4 | 2 / 2 | 96 stacks |
| Vault | 10 x 10 x 8 | 4 / 4 | 200 stacks |
| Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 stacks |
| Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 stacks |
| Silo | 10 x 10 x 16 | 2 / 2 | 1,000,000 of one item |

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

## Costs

| Container | Cost |
| --- | --- |
| Half | 8 Steel Beam, 8 Steel Pipe |
| Standard | 15 Steel Beam, 15 Steel Pipe |
| Tall, Double | 30 Steel Beam, 30 Steel Pipe |
| Vault, Splitter Vault, Collector Vault | 60 Steel Beam, 60 Steel Pipe, 40 Concrete |
| Silo | 150 Steel Beam, 100 Steel Pipe, 100 Concrete |

There is nothing to research yet: every size is unlocked from the start. Research and other costs may come in a later version.

## Good to know

- One item waiting at the front of a belt holds up the ones behind it. If Leftovers is blocked, connect a belt to the side port or make room on it.
- Hyperstorage's text is in English only for now.
- Beta: the rules are checked on a dedicated server by the mod's own tests, but playing on one with other players hasn't been tried yet.

## Before you uninstall

Empty and dismantle your containers first. They go with the mod, and so does what is in them.

## Good to have

Use the same mod version on the server and every client. Beta: keep a backup of your saves.

[Source](https://github.com/josh-tf/hyperstorage) · [Report a problem](https://github.com/josh-tf/hyperstorage/issues)
