# Hyperstorage

![Hyperstorage](docs/media/banner.png)

An unofficial [Satisfactory](https://www.satisfactorygame.com/) mod with storage containers in eight sizes, and rules for each one: what it keeps, what each output gives, and where everything else goes.

Built for Satisfactory 1.2.6 (CL520140) with SML 3.12.1. Windows client, plus Windows and Linux dedicated servers. In beta.

![The eight sizes, with what they hold and their belts in and out](docs/media/lineup.png)

## Get started

1. Build a container. They are beside the game's Industrial Storage Container in the build menu, unlocked from the start.
2. Connect belts as usual. Without rules it works as the game's do.
3. Use the container (the interact key) and press **Rules**.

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

![A Standard container and a Vault, with belts](docs/media/containers.png)

## Rules

![The rules window of a Vault, set up as a sorter](docs/media/rules.png)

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

[Report a problem](https://github.com/josh-tf/hyperstorage/issues)

Use the same mod version on host and clients, and keep a backup of saves you test with.

## See also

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
