# Containers

Containers unlock with the game's **Industrial Storage Container** (Tier 4). They are in the build menu under **Hyperstorage Containers**, after the game's **Storage**.

To have them in their own **Hyper** tab instead, open the pause menu > **Mods** > **Hyperstorage** and turn on **Show in the Hyper build menu tab**. The other Hyper mods share that tab.

## Standard containers

![Half, Standard, Tall, Double and Vault, to scale](images/lineup-standard.png)

| Container | In the build menu | Size (m) | Belts in / out | Holds |
| --- | --- | --- | --- | --- |
| Half | Hyper Half Container | 5 x 5 x 4 | 1 / 1 | 24 stacks |
| Standard | Hyper Container | 5 x 10 x 4 | 1 / 1 | 48 stacks |
| Tall | Hyper Tall Container | 5 x 10 x 8 | 2 / 2 | 96 stacks |
| Double | Hyper Double Container | 10 x 10 x 4 | 2 / 2 | 96 stacks |
| Vault | Hyper Vault | 10 x 10 x 8 | 4 / 4 | 200 stacks |

For comparison, the game's Storage Container holds 24 stacks and its Industrial one 48.

## Specialty containers

![Splitter Vault, Collector Vault and Item Silo, to scale](images/lineup-specialty.png)

| Container | In the build menu | Size (m) | Belts in / out | Holds | Good for |
| --- | --- | --- | --- | --- | --- |
| Splitter Vault | Hyper Splitter Vault | 10 x 10 x 8 | 1 / 4 | 200 stacks | Sorting a mixed belt |
| Collector Vault | Hyper Collector Vault | 10 x 10 x 8 | 4 / 1 | 200 stacks | Bringing several lines together |
| Item Silo | Hyper Item Silo | 10 x 10 x 16 | 2 / 2 | 1,000,000 of one item | A deep buffer |

An Item Silo holds one item at a time. While something is in it, any other item that arrives is [Leftovers](Container-Rules#leftovers).

## Which one?

- **Sorting:** Splitter Vault.
- **Lots of one item:** Item Silo.
- **A bit of everything, for building:** Vault, or Double if the ceiling is low.
- **A tight spot:** Half.
- **Not sure:** Vault. Ports you don't need can stay unconnected.

## The side port

Every size has one more output than the table says: the **side port**, at the bottom of one long side. It gives [Leftovers](Container-Rules#leftovers) until you change it. Without a belt it does nothing.

![The end and side of a Splitter Vault, with four outputs at the end and the side port round the corner](images/sorter.jpg)

## Port lights

The light over each output shows its rule, so you can check a container without opening it.

![Four outputs, lit white, cyan, amber and not at all](images/lights.jpg)

| Light | The output gives |
| --- | --- |
| White | **Anything** that is stored |
| Cyan | **Only these**: the items you picked |
| Amber | **Leftovers** |
| Dark | Nothing: it is **Off** |

An input is white when it is on and dark when it is off. The tall bars on the outside show how full the container is.

## Stacking

Containers stack on each other. Put one on an Item Silo and a support frame appears under it by itself, in the Silo's paint. Take the container away and the frame goes too.

![A Silo on its own, under a Vault and under another Silo, with the support frame](images/stacking.png)

## Costs

| Container | Cost |
| --- | --- |
| Half | 8 Steel Beam, 8 Steel Pipe |
| Standard | 15 Steel Beam, 15 Steel Pipe |
| Tall, Double | 30 Steel Beam, 30 Steel Pipe |
| Vault, Splitter Vault, Collector Vault | 60 Steel Beam, 60 Steel Pipe, 40 Concrete |
| Item Silo | 150 Steel Beam, 100 Steel Pipe, 100 Concrete |

Costs may change in a later version.
