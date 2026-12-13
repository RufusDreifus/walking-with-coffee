# Why do we spill coffee when we walk?

**Everyday Flow · Simulation 01**  ·  A numerical experiment with a level mug and an imposed walking motion

At 108 steps per minute, the coffee stays inside a smoothly moving mug. Add a 2 mm oscillation twice per step and it spills in about three-quarters of a second. The first big wave rises above the rim on the left and falls back inside. The next one clears the lip on the right.

[Download the complete source and measurements](https://raw.githubusercontent.com/RufusDreifus/walking-with-coffee/main/Coffee_Source.zip) · [Setup](setup.cpp) · [Configuration](defines.hpp) · [Results](results.csv) · [Licence](LICENSE.md)

## Findings

All three mugs follow a 1.8 Hz base motion, equivalent to 108 steps per minute. The values below are from the 1.5 mm grid. Peak rise refers to the right side in the first 0.80 s shown in the comparisons. The spill check covers all 3.00 s of each run.

| Case | Additional horizontal displacement | Peak of added acceleration | Peak rise | First detected spill |
| --- | --- | ---: | ---: | --- |
| A | None | 0 | 3.18 mm | None in 3 s |
| B | 2.00 mm at 3.60 Hz | 1.023 m/s² | 19.64 mm | 0.75 s |
| C | 0.889 mm at 5.40 Hz | 1.023 m/s² | 4.77 mm | None in 3 s |

With the additional motion near the first sloshing mode, successive pushes can add energy to the wave. B and C match the peak acceleration of the **added sinusoid**. Its displacement and frequency differ, as do the combined acceleration histories. The experiment illustrates one plausible route to a spill. Other gaits, phases, initial conditions or mugs can produce different results.

The [smooth motion](A_smooth.csv), [3.6 Hz](B_3.6Hz.csv), [5.4 Hz](C_5.4Hz.csv) and [fine-grid](B_fine_grid.csv) tables show the wall elevations and the liquid outside the cup at 10 ms intervals. The [pilot table](pilots.csv) includes a 1 mm trial. In these tables, `nan` indicates that the spill threshold was never reached.

## Run the simulation

Download [Coffee_Source.zip](Coffee_Source.zip) and open a Linux terminal in the extracted `Coffee_Source` folder. It contains the complete build sources, scripts, a renderer, the case inputs, CSV measurements and a detailed technical note. For computation you need g++ with C++17, the OpenCL loader, a working OpenCL driver, Python 3 and NumPy. To make the video, also install SciPy, Pillow, OpenMP and FFmpeg with libx264.

```bash
bash simulate.sh smoke
bash simulate.sh film
```

The first command checks the build with four snapshots. The second runs all three comparisons and the close-up in a fresh folder. Run the `CASES=… bash movie.sh` command printed at the end to render the film from that folder. Use `bash simulate.sh all` to include the pilots. The archive contains the scripts and exported measurements. The 3D fields are generated locally by these commands.

## Geometry and physics

The inside radius is 36 mm and the mug is 84 mm deep, with a nominal 4 mm wall. The fill depth is 73 mm, leaving 11 mm of headroom. Its geometrical liquid volume is about 297 mL. The main grid initially contains 296.31 mL because the shell is voxelized. The liquid represents black coffee with constant density 1,000 kg/m³, kinematic viscosity 1.0 × 10⁻⁶ m²/s and surface tension 0.060 N/m. Gravitational acceleration is 9.81 m/s².

In a frame following the mean walking speed, let ω = 2π × 1.8 rad/s. The prescribed cup coordinates in millimetres are

    x(t) = 6 sin(ωt) + b sin(nωt)
    z(t) = −9 cos(ωt)

The pairs (b, n) for A, B and C are (0, 2), (2, 2) and (8/9, 3). All displacements are amplitudes. The two extra motions have the same b(nω)². The liquid starts flat and at rest in the moving cup with an approximate hydrostatic density profile. The cup stays upright. The body force implements effective acceleration (−x″, 0, −g − z″) at the reference density, converted to lattice units and updated at the midpoint of each five-step block. There is no ramp or initial pitch. The assumed motion isolates a specific harmonic and does not come from tracking a walker.

The linear free-surface estimate for the first antisymmetric mode of a rigid circular cylinder uses the first positive root of the derivative of J₁. With R = 0.036 m and h = 0.073 m,

    k = 1.84118/R
    f₁ = sqrt[(g k + σ k³/ρ) tanh(k h)] / (2π) = 3.5913 Hz.

This is a small-amplitude estimate for a stationary cylinder. It motivates the choice of 3.6 Hz. Finite amplitude, vertical acceleration and the contact line may shift the actual response. The simulations do not measure a resonant peak by a frequency sweep.

## What counts as a spill?

Every 10 ms we integrate the liquid fraction in exterior cells with centres at radius ≥ 40 mm and height ≤ 80 mm. A spill is recorded when that volume first reaches 0.10 mL. This is a consistent check 4 mm below the rim. It occurs slightly after the first liquid reaches the outside. A local crest that exceeds the rim can return to the cup.

The chart uses an independent surface measure. It sums fill fraction up each column in a strip two cells wide at the inner right wall, within 4 mm of the central plane. It then averages those liquid-equivalent depths and subtracts 73 mm. This quantity can differ from the maximum crest in an overturning wave. The rim line is at +11 mm. Arrows show the direction of the in-plane velocity relative to the cup, averaged across the two central y planes. Arrow length and brightness use a nonlinear scale to keep the slower flow visible.

### Resolution check for B

| Cell width | Grid | Steps per second | Duration | Peak right rise through 0.80 s | Spill time |
| --- | --- | ---: | ---: | ---: | ---: |
| 2.0 mm | 64 × 48 × 64 | 6,000 | 3.00 s | 19.05 mm | 0.74 s |
| 1.5 mm | 86 × 66 × 88 | 8,000 | 3.00 s | 19.64 mm | 0.75 s |
| 1.2 mm | 108 × 82 × 112 | 10,000 | 0.90 s | 20.84 mm | 0.74 s |

Changing the detection threshold from 0.02 to 0.50 mL gives first detections between 0.74 and 0.76 s across these grids. A pilot at 1 mm amplitude on the coarse grid produced no recorded spill in 3 s. The 2 mm case was chosen to show a visible crossing. These tests support the qualitative outcome and approximate timing. The peak heights change with resolution. No convergence order, universal displacement threshold or validated spill volume is claimed.

## Numerical scope

- The solver is [FluidX3D by Dr. Moritz Lehmann](https://github.com/ProjectPhysX/FluidX3D/tree/abdc306b573c0869f638def4075667cec3826bd5). The build uses D3Q19 SRT in FP32, with SURFACE, VOLUME_FORCE and the Smagorinsky–Lilly SUBGRID model. The runs used PoCL 7.2 on a CPU.
- The largest absolute change in integrated liquid fraction relative to the initial volume is 0.315% across the main cases. This is a fill-volume diagnostic, distinct from exact LBM mass. Integrated exterior volume is an instantaneous inventory. It is not cumulative flux.
- Until the film cutoff at 0.80 s, sampled peak lattice speeds reached 0.065 in B and 0.0914 in the finer close-up. Later, near droplet impact, they reached 0.174 and 0.216 respectively. Density excursions and compressibility limit quantitative interpretation of this later splashing. The movie ends before those peaks.
- The outer box is closed. The mug walls are stationary voxel boundaries in the accelerating frame. Spilled liquid can hit the computational floor. There is no resolved gas dynamics, heat transfer, contact-angle calibration, hand feedback or cup rotation. No experimental validation was performed. Droplet sizes, wetting and late impact details are especially grid-dependent.
- The stoneware finish, handle and exposed cut surfaces are drawing elements. The custom ray caster reconstructs the 0.5 fill surface after a masked Gaussian filter of width 0.61 cell and interpolates the sampled fields in time. The opening uses the 1.2 mm grid from 0.54 to 0.80 s. The paired views use the 1.5 mm grid from 0 to 0.80 s with brief holds. Only the movie is slowed. The measurements use original snapshots, before visual filtering.

## Study and software credits

The question comes from H. C. Mayer and R. Krechetnikov, [Walking with coffee: Why does it spill?](https://doi.org/10.1103/PhysRevE.85.046117), Physical Review E 85, 046117 (2012). Their experiments with people carrying cups earned the [2012 Ig Nobel Prize in Fluid Dynamics](https://improbable.com/ig/winners/). Their paper discusses real walking motions, transients, noise and attention. The motions and measurements here belong to a separate, idealized computational experiment.

This is an **altered version** of FluidX3D. The upstream commit is [abdc306](https://github.com/ProjectPhysX/FluidX3D/tree/abdc306b573c0869f638def4075667cec3826bd5). Inside the archive the two modified files are **src/setup.cpp** and **src/defines.hpp**. The copies in this repository’s root are byte-for-byte identical. The original numerical kernels are unchanged. The complete altered setup and configuration, pilot setup, remaining build sources and original licence notice are included.

The original [pilot setup](pilot_setup.cpp) is retained separately. The original [FluidX3D licence](LICENSE.md) applies. Please retain its copyright, attribution and conditions. For scientific publication, follow the [FluidX3D citation guidance](https://github.com/ProjectPhysX/FluidX3D#references).

**Source archive SHA-256**

`1fcf63f5047cb611bcc84542cc8936de8d166e31573d84b9387434ce004cb3a3`
