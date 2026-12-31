# Container rules

Use the container and press **Rules**, under the game's own buttons. Change what you need and press **Save**. Your interact key or Esc closes the window without saving, and **Contents** goes back to the items. Tab moves between its buttons and fields, and Enter or Space presses the button with the white outline.

A new container keeps anything and gives anything, as the game's do.

![The rules of a new Vault: it keeps anything, every output gives anything, and the side port gives Leftovers](images/ui-rules-new.png)

The rules answer three questions, from top to bottom: what does it **keep**, what does each output **give**, and which inputs are **on**?

## What it keeps

| Choice | What it does |
| --- | --- |
| **Anything** | Keeps every item until the container is full |
| **Only these** | Keeps the items you pick, up to 12. With none picked, it keeps to the first item that arrives |
| **All but these** | Keeps everything except the items you pick, up to 12 |
| **What the outputs give** | Keeps whatever its outputs are set to give, so there is no second list to fill in |

**At most, of each item** is a limit for every item on its own. Set it to 500 and the container takes 500 plates, 500 screws and so on. More than that becomes Leftovers. Without a limit, one item can fill the container and shut out the rest.

Press **+ Item** to pick items, and click an item in the list to take it off. What is already in the container comes first in the picker.

![Picking items, with a search box and a count of how many are chosen](images/ui-picker.png)

## What each output gives

Every output has its own rule, the side port too.

| Choice | What it does |
| --- | --- |
| **Anything** | Gives whatever is stored, starting with what lies first in the container |
| **Only these** | Gives the items you pick, up to 12 |
| **Leftovers** | Gives what the container turned away, never what it stored |
| **Off** | Gives nothing |

**Leave in here** holds back that many of each item, so there are always some for you to grab. It is there for outputs set to **Anything** or **Only these**, and each output has its own number.

## Leftovers

An item becomes a Leftover when the container:

- doesn't keep it,
- already has as many as **At most** allows, or
- has no room for it.

Leftovers go out through any output set to **Leftovers**. In a new container that is the side port.

**Connecting a belt there is the switch.** Without one, an item that is turned away waits, and its belt stops behind it, as at a full container in the game.

## Inputs

Click an input to turn it off. Its belt stops without you having to remove it.

## Start from

Four sets of rules to begin with. Each one replaces everything in the window. Change them as you like before you save.

| Set | What it sets up |
| --- | --- |
| **Normal** | Keeps and gives anything, as a new container |
| **One item** | Keeps only the first item that arrives |
| **Sorter** | Each output gives one item, taken from what is already inside. Keeps at most 1,000 of each |
| **Overflow** | Every output gives Leftovers: it fills up, then passes everything else on. What it stored stays for you |

![A Splitter Vault started from Sorter, with an item for each of its four outputs](images/ui-rules-sorter.png)

## Copy and paste

**Copy** and **Paste** carry the rules to another container, also one of another size. If it has fewer ports, the rules of the extra ones are left out.

## By hand

- You can only put in items the container keeps. The **At most** limit is for belts, so you can go over it by hand.
- Changing the rules never removes what is already stored.

## What the top line says

| Message | What to do |
| --- | --- |
| **35% full** | Nothing, it is working |
| **Stopped: an item it doesn't keep is waiting, and no Leftovers output has a belt.** | Connect a belt to the side port, or keep that item |
| **Stopped: Leftovers is blocked. Its belt is full or too slow.** | Make room at the end of that belt, or use a faster one |

![A container with a stopped belt: the line at the top says why](images/ui-rules-stopped.png)
