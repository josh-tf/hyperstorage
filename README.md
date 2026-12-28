# Hyperstorage

![Hyperstorage](docs/media/banner.png)

An unofficial [Satisfactory](https://www.satisfactorygame.com/) mod: additional storage options in eight sizes, with advanced rules for each container: what it keeps, what each output gives, and where everything else goes.

Built for Satisfactory 1.2.6 (CL520140) with SML 3.12.1. Windows client, plus Windows and Linux dedicated servers. In beta.

## Get started

1. Build a container. They are beside the game's Industrial Storage Container in the build menu, unlocked from the start. Prefer them in one place? Pause menu > **Mods** > **Hyperstorage** > **Show in the Hyper build menu tab** moves them to their own **Hyper** tab, shared with the other Hyper mods when installed.
2. Connect belts as usual. Without rules it works as the game's do.
3. Use the container (the interact key) and press **Rules**.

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

![Splitter Vault, Collector Vault and Silo, to scale](docs/media/lineup-specialty.png)

| Container | Size (m) | Belts in / out | Holds | Good for |
| --- | --- | --- | --- | --- |
| Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 stacks | Sorting a mixed belt, an item for each output |
| Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 stacks | Bringing several lines together |
| Silo | 10 x 10 x 16 | 2 / 2 | 1,000,000 of one item | A deep buffer. Anything else that arrives is Leftovers |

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
| Silo | 150 Steel Beam, 100 Steel Pipe, 100 Concrete |

There is nothing to research yet: every size is unlocked from the start. Research and other costs may come in a later version.

## Good to know

- One item waiting at the front of a belt holds up the ones behind it. If Leftovers is blocked, connect a belt to the side port or make room on it.
- An output set to Anything gives what lies first in the container. It doesn't mix items evenly.
- Hyperstorage's text is in English only for now.
- Beta: the rules are checked on a dedicated server by the mod's own tests, but playing on one with other players hasn't been tried yet.

## Before you uninstall

Empty and dismantle your containers first. They go with the mod, and so does what is in them.

[Report a problem](https://github.com/josh-tf/hyperstorage/issues)

Use the same mod version on host and clients, and keep a backup of saves you test with.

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
