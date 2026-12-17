# Can stirring save your coffee?

**Everyday Flow · Coffee 02**  
A follow-up to [Walking with coffee](https://github.com/RufusDreifus/walking-with-coffee/tree/main), inspired by Vadym Mochalin’s classroom demonstration.

In the four filmed cases, the first spill came within 0.74–0.76 s. The difference was how much coffee was outside the mug by 0.80 s.

| Stirring schedule | Volume outside |
| --- | ---: |
| No stirring | 1.48 mL |
| Start with the first step | 1.68 mL |
| Start one second early and continue | 0.42 mL |
| Start one second early and switch off the stirrer at the first step | 0.43 mL |

All four use the same prescribed walking motion, 11 mm of headroom and a 1.5 mm grid. The rotating stirrer uses a simplified volume force. The numbers depend on the grid, spoon position and observation time. A separate starting-angle test predicted a dry first second on one grid and a small spill on another.

## Explore Part 2

- [Method, caveats, 17 runs and reproduction instructions](stirring/README.md)
- [Results table](stirring/observations/summary.csv) and [individual time series](stirring/observations)
- [Stirring force](stirring/src/kernel.cpp), [mug setup](stirring/src/setup.cpp) and [configuration](stirring/src/defines.hpp)
- [Build script](stirring/build.sh), [run matrix](stirring/runs.sh), [analysis](stirring/study.py) and [renderer](stirring/art)

This branch includes an altered version of [FluidX3D by Dr. Moritz Lehmann](https://github.com/ProjectPhysX/FluidX3D/tree/abdc306b573c0869f638def4075667cec3826bd5). See [the original licence](stirring/LICENSE.md). All Part 2 source and measurements are under **stirring/**. The other files at the repository root belong to [Part 1](https://github.com/RufusDreifus/walking-with-coffee/tree/main).
