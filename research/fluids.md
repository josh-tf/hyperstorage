# Can one tank have a rule for each pipe port?

Yes. Test of 2026-12-27 with `TankTest/` (`build-test.sh TankTest`) on a dedicated server, measured, saved, loaded and measured
again. Log of the last run: [tank-test-2026-12-27.log](tank-test-2026-12-27.log).

## How
The game gives a building one fluid box, and one flow limit, for all its pipes. So here each port is a component that is a fluid
integrant itself: a small box on a pipe network of its own. The tank moves fluid between its store and those boxes on its factory
tick. A shut port is one the tank doesn't fill or empty. "Above 95%" means the port may take only what is over 95%, so nothing
opens and closes and nothing needs tuning, unlike Hyperpipes' Overflow Valve.

- Port box: `max(5, limit / 10)` m³, limit in m³/s.
- **Outputs need `AddedPressure`** (10 m here). Without it a climb stopped after a load, and 60,000 a minute with an overflow fell to 18,000.

## Results
| Rule, at 600 m³ a minute | Before and after the load |
| --- | --- |
| Overflow above 95%, water and nitrogen | level 95.0%, main 300, overflow the other 300 |
| Reserve: second output above 50% | level 50.0%, main 300, second gets the 120 to spare |
| Byproduct first, fresh water below 30% | level 30%, fresh fills the gap; none when the byproduct is enough |
| Batches, 80% down to 20% | level 20 to 80% |
| Ports off | 0 |
| Two fluids, a room each | separate networks, exact rates |
| Wrong fluid, also in an empty locked tank | refused |
| Output 5 and 8 m up, no pump | full rate |
| Output 25 m up, no pump | 0 |

| Faster | Result |
| --- | --- |
| 60,000, one in, one out, level or 8 m up | exact |
| 60,000 with overflow | all 60,000 taken in; level 95% |
| 60,000 with overflow, pipes in 4 pieces | 51,000 in before the load, 60,000 after; level 90 to 100% |

## Known limits
- **A line that is backed up gives a slow consumer less than it asks for** from about 30,000 up: 8,300 of 9,000, 15,500 of 18,000, and
  about 9,000 of 18,000 with the pipe in 4 pieces. The rest goes to the overflow. It is the same with no rules set, and Hyperpipes'
  research saw 75 to 80% without a tank, so it looks like the game's pipes and not the rules. Not proven: there was no run without a tank here.
- 15 m up without a pump ran before the load and not after. Count on 10 m.
- The 23 and 22 failed checks in the log are all the lines above, or levels up to 97.4% where the test wanted 97%.

## Not tested
Pipes built by a player onto such a port, the pipe window's flush buttons, blueprints, and a client on a server.
