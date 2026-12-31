# Fluid tanks

Tanks unlock with the game's **Industrial Fluid Buffer** (Tier 5). They are in the build menu under **Hyperstorage Tanks**.

![The eight fluid tanks, to scale](images/lineup-tanks.png)

| Tank | Size (m) | Pipes in / out | Holds | Takes | Lifts to |
| --- | --- | --- | --- | --- | --- |
| Small Tank | 5 x 5 x 6.5 | 1 / 1 | 400 m³ | any fluid | 10 m |
| Large Tank | 10 x 10 x 12.5 | 2 / 2 | 5,000 m³ | any fluid | 12 m |
| Fluid Silo | 16 x 16 x 24 | 2 / 3 | 50,000 m³ | any fluid | 20 m |
| Multi Tank | 12 x 12 x 12 | 4 / 4 | 4 x 1,250 m³ | any fluid, one in each | 12 m |
| Oil Silo | 16 x 16 x 10 | 2 / 3 | 25,000 m³ | Crude Oil or Heavy Oil Residue | 10 m |
| Fuel Silo | 9.5 x 16 x 10 | 2 / 2 | 12,000 m³ | one of the five fuels | 10 m |
| Water Tower | 12 x 12 x 24 | 1 / 3 | 10,000 m³ | Water | 40 m |
| Gas Tank | 12 x 12 x 14 | 1 / 3 | 10,000 m³ | Nitrogen Gas | 10 m |

The five fuels are Fuel, Turbofuel, Liquid Biofuel, Rocket Fuel and Ionized Fuel. For comparison, the game's Fluid Buffer holds 400 m³ and its Industrial one 2,400.

**Lifts to** is how high the outputs push without a pump. A port passes as much as the pipe on it, so faster pipes such as [Hyperpipes](https://github.com/josh-tf/hyperpipes) work at full speed.

## The window

Use a tank to open its rules. The top line says what is in it. Below that, every pipe has its own rule, named by the side of the tank it is on. Press **Save** when you are done.

![A Large Tank started from Overflow: output 1 always gives, output 2 only what is over 95%](images/ui-tank-overflow.png)

## Inputs

| Choice | What it does | Light |
| --- | --- | --- |
| **Always** | Fills the tank whenever there is room | White |
| **Up to a level** | Only fills it up to the level you set | Cyan |
| **Off** | Closed | Dark |

## Outputs

| Choice | What it does | Light |
| --- | --- | --- |
| **Always** | Gives as long as there is anything in the tank | White |
| **Above a level** | Gives only what is over the level you set | Amber |
| **In batches** | Waits until the tank reaches the first level, then gives until it is down to the second | Cyan |
| **Off** | Closed | Dark |

## Start from

| Set | What it sets up |
| --- | --- |
| **Normal** | Every port open |
| **Overflow** | The last output gives only what is over 95% |
| **Reserve** | Output 1 can use everything. The others stop at half |
| **Byproduct first** | The last input only tops the tank up to 30%. For tanks with two inputs |
| **Batches** | Every output gives from 80% down to 20% |

With one output, or in a Multi Tank, **Overflow** and **Reserve** go for every output, as each one is the only way out.

## Keeping a tank to one fluid

The button beside the top line says **Any fluid**. Press it while there is fluid in the tank and it becomes **Only** that fluid. The tank then refuses any other, also when it runs empty. A Water Tower and a Gas Tank take only one fluid, so they don't have the button.

## Changing the fluid

1. Stop what feeds the tank, or turn its inputs **Off** and save.
2. Press **Empty**, then **Tank and its pipes**.
3. If the button says **Only ...**, press it to go back to **Any fluid**, and save.
4. Connect the new fluid.

![Empty asks what to throw away: the tank only, or the tank and its pipes](images/ui-tank-empty.png)

**Tank only** is rarely enough: what stays in the pipe runs back in and the tank has the old fluid again.

> **Tank and its pipes** also empties everything else on those pipes, such as other buffers. What you empty is gone.

## Multi Tank

Four tanks on one base, numbered on the outside. Each has a fluid of its own, one input and one output: input 1 and output 1 belong to tank 1, and so on.

![The window of a Multi Tank, with four fluids](images/ui-tank-multi.png)

## Stacking

A Small Tank, Large Tank, Fluid Silo or Multi Tank can stand on another of its own kind. A support frame appears between them. Each keeps its own pipes and rules: they don't share fluid.

![A Small Tank, Large Tank, Fluid Silo and Multi Tank, each on another of its kind with a support frame between them](images/stacking-tanks.png)

## Costs

| Tank | Cost |
| --- | --- |
| Small Tank | 10 Steel Beam, 10 Steel Pipe, 5 Copper Sheet |
| Large Tank | 40 Steel Beam, 40 Steel Pipe, 30 Copper Sheet |
| Fluid Silo | 200 Steel Beam, 150 Steel Pipe, 150 Copper Sheet |
| Multi Tank | 60 Steel Beam, 60 Steel Pipe, 40 Copper Sheet |
| Oil Silo | 120 Steel Beam, 80 Steel Pipe, 80 Copper Sheet |
| Water Tower | 80 Steel Beam, 80 Steel Pipe, 40 Copper Sheet |
| Fuel Silo, Gas Tank | 80 Steel Beam, 60 Steel Pipe, 50 Copper Sheet |

Costs may change in a later version.
