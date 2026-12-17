# Can stirring save your coffee?

**Everyday Flow · Coffee 02**  
A numerical test inspired by Vadym Mochalin’s comment on [the first coffee post](https://www.linkedin.com/feed/update/urn:li:activity:7538980352283791360/).

Take the mug that spilled in [Part 1](https://github.com/RufusDreifus/walking-with-coffee/tree/main). Hold the fill level and walking motion fixed. Start stirring at the first step, then try it again after giving the coffee a one-second head start. Finally, switch off the stirring force just as the walk begins.

## What happened in the film?

These are the four 1.5 mm cases at the reference starting angle. The labels A–D belong to this film. All use the walking motion of Part 1, mug B.

| Case | Stirring schedule | First 0.10 mL outside | Outside at 0.80 s | Outside at 1.00 s |
| --- | --- | ---: | ---: | ---: |
| A · control | No stirring | 0.75 s | 1.48 mL | 1.89 mL |
| B · stirred | Begin at the first step | 0.74 s | 1.68 mL | 1.78 mL |
| C · headstart | Begin 1 s earlier and continue | 0.76 s | 0.42 mL | 0.42 mL |
| D · removed | Begin 1 s earlier and switch off the force at the first step | 0.76 s | 0.43 mL | 0.47 mL |

**The first spill came at almost the same time in all four cases. The amount outside was much smaller when the coffee was already swirling.** The 0.80 s comparison matches the cutoff in Part 1. By 1.00 s, the ordering of A and B has reversed. A claim that stirring from step one always makes a spill worse would be misleading. The hundredths show computed values for reproducibility. The grid and model do not establish that level of physical accuracy.

In a fifth case, the unstirred mug waited one second before the walk. The volume outside at 0.80 s was 1.43 mL, close to the 1.48 mL in A. Merely leaving the numerical initial condition to settle for a second had a much smaller effect than pre-stirring in this comparison. No exterior liquid was detected during any preparatory interval.

## What about angular momentum?

The spoon applies torque and the mug walls exchange angular momentum with the liquid. Treating the coffee as an isolated gyroscope would miss those interactions. The moving, curved free surface can support waves while the liquid rotates.

The calculation estimates vertical angular momentum about the moving mug axis from the liquid fraction and the velocity relative to the cup. The diagnostic bulk rotation rate is Lz/(2π Iz), using constant reference density and only the interior below the lip. It is a weighted average. The local velocity field is nonuniform.

Cases C and D start walking with a rotation estimate of 0.63 rev/s. At 0.75 s the estimates are 0.75 and 0.47 rev/s respectively. The flow in D retains substantial rotation after forcing stops. The similar early exterior volumes in C and D make the state of the liquid at the first step worth testing experimentally. They do not isolate angular momentum from wave phase, changes in the free surface or dissipation.

## Does the starting position matter?

The table gives the exterior volume at 0.80 s, with time of first 0.10 mL crossing in parentheses. Angles are measured from the positive x axis at the start of the stirrer ramp. Each row compares the same starting angle with two different schedules.

| Grid | Initial angle | Stir from first step | Stir from 1 s before |
| --- | ---: | ---: | ---: |
| 1.5 mm | 0° | 1.682 mL (0.74 s) | 0.419 mL (0.76 s) |
| 1.5 mm | 90° | 0.697 mL (0.75 s) | 0.087 mL (0.81 s) |
| 2.0 mm | 0° | 1.244 mL (0.75 s) | 0.197 mL (0.77 s) |
| 2.0 mm | 90° | 0.351 mL (0.77 s) | 0.000 mL (none) |
| 2.0 mm | 180° | 0.515 mL (0.75 s) | 0.000 mL (none) |
| 2.0 mm | 270° | 0.447 mL (0.75 s) | 0.000 mL (none) |

Starting the stirrer 90° farther around the mug was an interesting check. In the early-start case, the 2 mm grid detected no crossing through 1.01 s. On the 1.5 mm grid the exterior inventory reached 0.087 mL at 0.80 s and crossed 0.10 mL at 0.81 s. A prediction of a completely dry walk did not survive refinement. The other two coarse angles have yet to be checked on a finer grid. These are deterministic sensitivity tests, not repeated observations of a probability.

## What the solver does

The cylindrical mug has an inner radius of 36 mm, outer radius of 40 mm, internal depth of 84 mm and initial level of 73 mm. The nominal clearance is 11 mm. On the 1.5 mm grid the initial fill is about 296 mL. The liquid has density 1,000 kg/m³, kinematic viscosity 1.0 × 10⁻⁶ m²/s and surface tension 0.060 N/m. Gravity is 9.81 m/s².

For t ≥ 0, ω = 2π × 1.8 rad/s. Coordinates in millimetres relative to mean forward motion follow

    x(t) = 6 sin(ωt) + 2 sin(2ωt)
    z(t) = −9 cos(ωt)

At 108 steps per minute the second harmonic is 3.60 Hz. A linear stationary-cylinder estimate at rest gives 3.59 Hz for the first antisymmetric sloshing mode. It uses k = 1.84118/R and f = sqrt[(g k + σ k³/ρ) tanh(k h)]/(2π). This is an intentionally severe near-resonant case. Stirring can change the dynamics. The calculation does not establish a resonance frequency for the swirling liquid or measure an actual walker.

The moving frame applies effective acceleration (−x″, 0, −g − z″) at reference density. The translation term is sampled at the midpoint of each block of five lattice steps. During any preparation interval the mug experiences gravity alone apart from the stirrer. Time zero is the start of the imposed walking acceleration. The model imposes neither a sudden velocity impulse nor a hand trajectory from rest.

### Stirring model

The code in [src/kernel.cpp](src/kernel.cpp) drives a spoon-shaped region using a smoothed volume force. The target velocity is that of rotation about the mug axis, ramping linearly to 2 rev/s in 0.12 s. The centre follows a 21 mm orbit. A broad end with semiaxes 8.5, 2.7 and 16 mm is centred 25 mm above the bottom. A shaft of nominal radius 2.5 mm extends upward. The velocity penalty has a nominal 0.4 ms relaxation time. The solver applies the half-force correction implicitly.

The forcing region is permeable. It injects momentum without displacing liquid like a solid utensil. The shiny spoon in the film marks its path. In D, the penalty vanishes at t = 0. There is no stationary obstacle or withdrawal splash. The one-second difference in B and C amounts to two full turns once both have reached full speed. From t = 0.12 s the nominal stirrer positions then coincide, so differences in the liquid can persist even with matching forcing.

### Diagnostics and limitations

Every 0.01 s the code sums the liquid volume in cells with centres at radius ≥ 40 mm and height ≤ 80 mm above the bottom, at least 4 mm below the lip. The first sample reaching 0.10 mL defines a spill. A crest above the rim can fall back inside, and a small amount outside may stay below the threshold. The measurement is instantaneous. Liquid can leave that region, so successive values can decrease. Integrating the curve would have units of volume × time.

The right-wall signal averages the column-integrated liquid depth across two inner cell columns within 4 mm of the centre plane, then subtracts 73 mm. In an overturning wave it can differ from the highest point of the surface. The film uses a masked 0.61-cell Gaussian filter and linear time interpolation for rendering only. It shows slow motion with a change of time scale for the replay. The metrics use the unfiltered snapshots.

The 1.5 mm grid has 86 × 66 × 88 cells and 8,000 time steps/s. The 2 mm check uses 64 × 48 × 64 and 6,000 time steps/s. The calculation uses D3Q19, SRT, FP32, SURFACE, VOLUME_FORCE and the SUBGRID model on PoCL 7.2 CPU OpenCL. At the reference angle and 0.80 s the coarser A, B, C and D values were 1.09, 1.24, 0.20 and 0.40 mL. Differences between grids exceed the small C–D difference on the finer grid. No quantitative convergence or validation against a real mug is claimed.

Among the four filmed runs, the largest change in total integrated fill relative to walking time zero is 0.28% or less through 1.00 s. The fill diagnostic differs from exact LBM mass. In a roughly 296 mL mug its absolute variation is comparable to some of the small exterior volumes. Maximum sampled lattice speed in majority-liquid cells stays below 0.09 until the 0.80 s cut, then reaches 0.174 by 1.00 s. Detached drops can impact the closed outer domain. Surface tension, wetting, unresolved boundary layers, the forcing mask and later impact dynamics all limit the precision of the volume estimates. There is no calibrated contact angle, air flow, thermal model, mug rotation or human feedback.

## Reproduction

Read [the measurements](observations/summary.csv) to compare schedules, starting angles and thresholds. Use the following commands from the folder containing this README and the src directory. The build needs a Linux C++17 compiler, the OpenCL loader and a working OpenCL device and driver. Rendering also needs OpenMP and FFmpeg with libx264. The original environment used g++ 14.2, NumPy 2.3.5, SciPy 1.17, Pillow 13 and FFmpeg 7.1.

    python3 -m venv .venv
    source .venv/bin/activate
    python3 -m pip install -r requirements.txt
    bash build.sh
    bash runs.sh smoke
    DATADIR=runs/my-film bash runs.sh film
    CASES=runs/my-film bash movie.sh

Use a fresh DATADIR. The film calculation runs the four reference cases. For the full comparison use the following commands.

    DATADIR=runs/my-study bash runs.sh all
    python3 study.py runs/my-study
    CASES=runs/my-study JOBS=4 bash movie.sh

The solver selects a device automatically. Keep the original labels under review after changing the setup or hardware. The movie script checks the threshold crossings and major ordering before encoding. The default output is movie/Coffee_Stirring.mp4.

The observations folder contains the CSV histories and the setup for every run. The complete field arrays are regenerated by the simulation commands above. The four cases used by the renderer are control, stirred, headstart and removed.

An individual run takes the case name, target rev/s, initial phase in radians, bore in cells, steps per second, and final snapshot index. Optional arguments control seconds of preparation, orbit radius in mm, penalty time in seconds, and elapsed shutoff time from the start of the preparation. A negative shutoff time leaves the forcing active. For example, use the following to model case D.

    DATADIR=runs/single bash runs.sh demo 2 0 48 8000 106 1 21 0.0004 1

### Reading the data

- Each case has a case.txt file with physical and lattice inputs. Lengths are in metres unless a field is labelled mm. Where the optional remove key is absent the stirrer remains active.
- measurements.csv gives the imposed kinematics, volume diagnostics, vertical angular momentum and rotation estimate. Use outer4_ml for the direct exterior diagnostic. The other two exterior columns use different vertical cutoffs. pre.csv records an exterior check during preparation.
- comparison.csv contains the wall elevations and the exterior inventory recalculated from exported 8-bit liquid fractions. The analysis checks that the absolute discrepancy from the solver’s exterior volume stays below 0.003 mL. It also checks matching cup histories, finite values and zero preparatory loss.
- summary.csv lists threshold crossing times at 0.02, 0.10, 0.25 and 0.50 mL. Empty entries indicate no detected crossing through the last sample in that case. Use the fixed-time columns and first-second peak for comparisons. Individual runs last 1.01–1.20 seconds after walking starts.
- The full fields are stored in time, z, y, x order with fractions divided by 255 on reading. The vertical centre-plane velocity components x and z are in m/s, ordered by time, component, z, x. The renderer reads raw or compressed fields.

## Origin and permissions

This is an **altered version** of [FluidX3D by Dr. Moritz Lehmann](https://github.com/ProjectPhysX/FluidX3D/tree/abdc306b573c0869f638def4075667cec3826bd5). The case and numerical settings are in [src/setup.cpp](src/setup.cpp) and [src/defines.hpp](src/defines.hpp). This follow-up also changes [src/kernel.cpp](src/kernel.cpp) to implement the moving stirrer. The complete build sources are included. Keep the original [licence](LICENSE.md) with the source and observe its restrictions. When publishing results from a modified version, publish the altered source as well. For scientific work see [the author’s citation guidance](https://github.com/ProjectPhysX/FluidX3D#references).

The Khronos header licence is in src/OpenCL. LodePNG carries its notices in the source. Fraunces, IBM Plex Sans and DM Mono are included with their OFL notices. The custom renderer is in art. The original walking question was investigated experimentally by [H. C. Mayer and R. Krechetnikov, Physical Review E 85, 046117 (2012)](https://doi.org/10.1103/PhysRevE.85.046117).
