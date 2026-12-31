# FAQ

## My belt stopped. Why?

Open **Rules** and read the line at the top. It is nearly always one of these:

1. **An item it doesn't keep is waiting**, and no Leftovers output has a belt. Connect one to the side port, or keep that item.
2. **Leftovers is blocked.** The belt on the side port is full. Send it somewhere that always takes more, such as an AWESOME Sink.
3. **The container is full.** Same answer: a belt on the side port keeps the line moving.

An item waiting at the front of a belt holds up the ones behind it, even if the container would keep those.

## I started from Sorter and nothing is stored

**Sorter** keeps only what its outputs give. If the container was empty, the outputs say **Nothing yet** and you still have to pick an item for each.

## Why does one output give the same item all the time?

An output set to **Anything** gives what lies first in the container. It doesn't mix items evenly. Set it to **Only these** to choose.

## How do I make an Item Silo take another item?

Take out everything that is in it. If it keeps **Only these**, change the item there too: with no item picked, it remembers the first one that arrived.

## Does a container slow my belts down?

It shouldn't. In a test on a dedicated server, containers with these numbers of ports and slots, and no rules set, passed 240,000 items a minute on every belt. What fast belts do need is depth: at speeds like that, a small container fills in seconds.

## My tank refuses a fluid

Look at the line above the rules:

- **A pipe going in has a fluid this doesn't take.** The tank is made for another fluid, kept to another fluid, or still has some in it.
- **A pipe going out still has another fluid in it.** The old fluid is in the pipe.

Both are solved by [changing the fluid](Fluid-Tanks#changing-the-fluid) the right way: empty the tank and its pipes.

## Do blueprints keep the rules?

Yes, for containers and tanks. A tank comes out of a blueprint empty.

## Do I need to research anything?

No. The containers unlock with the game's Industrial Storage Container, and the tanks with its Industrial Fluid Buffer. If your save started on version 0.4.2 or earlier, everything stays unlocked.

## Does it work in multiplayer?

The rules are checked on a dedicated server by the mod's own tests, but playing on one with other players hasn't been tried yet. Please [report](https://github.com/josh-tf/hyperstorage/issues) what you find.

## What if I uninstall the mod?

Its containers and tanks go, and so does everything in them. Before you uninstall, empty and dismantle them. Dismantling a container gives back the items in it. A tank's fluid is lost, so use it up or pump it elsewhere first.

## Can I use it in my language?

Yes: it follows your game's language, English and 12 more. They are machine translations, and [corrections are welcome](https://github.com/josh-tf/hyperstorage/blob/main/translations/README.md).
