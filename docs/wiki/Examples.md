# Examples

In the pictures, the colour of a line out is the colour of that port's light: white for **Anything**, cyan for **Only these**, amber for **Leftovers**.

**Containers:** [sort a mixed belt](#sort-a-mixed-belt) · [a stock for building](#a-stock-for-building-that-never-blocks) · [clean up a belt](#clean-up-a-belt-with-stray-items) · [keep some back](#keep-some-back-from-the-factory) · [fill up on the way past](#fill-up-on-the-way-past)

**Tanks:** [never block a refinery](#never-block-a-refinery) · [use byproduct water first](#use-byproduct-water-first)

## Sort a mixed belt

![A mixed belt into a Splitter Vault, an item out of each of its four outputs, and the rest out of the side port](images/example-sorter.png)

1. Build a Splitter Vault and connect the mixed belt.
2. Open **Rules** and start from **Sorter**.
3. Pick an item for each of the four outputs. If some items are already inside, the first four are filled in for you.
4. Connect the side port to the next sorter or an AWESOME Sink.

The side port takes every item you didn't pick, and anything over 1,000 of each. More than four items? Chain another Splitter Vault to the side port.

## A stock for building that never blocks

![Mixed items into a Double, which keeps up to 500 of each; the rest goes from the side port to a sink](images/example-stock.png)

1. Keep **Anything**, with **At most, of each item** set to 500.
2. Turn the outputs **Off**.
3. Connect the side port to an AWESOME Sink.

You always have up to 500 of each item to grab, and the belt keeps moving.

![These rules in the window of a Double](images/ui-rules-stock.png)

## Clean up a belt with stray items

![A belt of screws with stray plates into a Standard; screws go on to the machines, plates out of the side port](images/example-clean.png)

1. Keep **Only these**, with the item that belongs on the belt.
2. Leave the output on **Anything** and connect it to your machines.
3. Connect the side port to a sink.

## Keep some back from the factory

1. Set the output to **Anything**, with **Leave in here** at 200.
2. Connect it to your machines.

They get the rest, and 200 of each item stay for you.

## Fill up on the way past

![A belt runs into a Tall and on out of it: the container fills first, then everything carries on](images/example-overflow.png)

1. Put a container in the middle of a belt line.
2. Start from **Overflow**.

It fills first, then everything carries on down the line. What it stored stays in it for you.

## Never block a refinery

A refinery stops when its byproduct has nowhere to go. Give that byproduct a second way out.

![Heavy Oil Residue into a Large Tank: output 1 always feeds the main use, output 2 takes what is over 95%](images/example-residue.png)

1. Run the byproduct, such as Heavy Oil Residue, into a Large Tank.
2. Start from **Overflow**.
3. Connect output 1 to what you want to make from it, and output 2 to something that can always take more.

Output 2 only opens above 95%, so the main use comes first and the tank never fills up.

## Use byproduct water first

Aluminium gives water back. If fresh water fills the pipes first, that water has nowhere to go and the line stops.

![Byproduct water always fills a Large Tank, fresh water only up to 30%, and both go out to the refineries](images/example-water.png)

1. Connect the byproduct water to input 1 of a Large Tank, and fresh water to input 2.
2. Start from **Byproduct first**.
3. Connect the outputs to the refineries that need water.

Fresh water only tops the tank up to 30%. The rest of the room is always there for the byproduct.
