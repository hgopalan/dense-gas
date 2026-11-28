# DamBreak

## Purpose

Checks that the gas layer moves under the reduced gravity
g' = g (gas density - air density) / gas density, and that the keys of the
scheme and of the time control reach FLUME's solver. A layer at rest, 2 m deep
on one side of a dam and 1 m deep (or absent) on the other, is released on
flat ground and compared with the exact solution of the shallow-water dam
break with g' in place of g.

## Files

| File     | Contents                                                              |
|----------|-----------------------------------------------------------------------|
| `inputs` | 400 x 4 cells of 0.25 m on [0, 100] x [0, 1] m in 7 boxes; gas 2.45 kg/m3 in air of 1.225 kg/m3 (g' = 4.905 m/s2); dam at x = 50 m; stop at 7 s; plotfile prefix `dam` |

The check script is FLUME's `Tests/check_dam_break.py`, run from
`Submodules/FLUME`; its header states the exact solution. `Tests/check_files.py`
and the driver, `Tests/run_case.py`, are shared by all cases and stay in
`Tests/`.

## Data

None. The case uses no external data.

## How to run

From a build directory:

```bash
mpiexec -n 2 ./densegas ../Tests/DamBreak/inputs
```

```bash
python3 ../Submodules/FLUME/Tests/check_dam_break.py dam --time 7 --direction x --position 50 --surface-lo 2 --surface-hi 1 --gravity 4.905 --l1-max 0.02 --plateau-rtol 0.005 --shock-cells 1
```

## Expected Results

The exact solution depends on g' only through the time scale: at 7 s with
g' = 4.905 m/s2 the constant state has depth 1.4538 m and velocity 0.9233 m/s,
the shock moves at 2.9579 m/s and is at 70.7 m, and the rarefaction has reached
28.1 m. Neither has met a wall.

| Run                         | L1 error, depth | L1 error, discharge | Other                          |
|-----------------------------|-----------------|---------------------|--------------------------------|
| first order (default)       | 0.80 %          | 1.58 %              | constant state within 0.19 %; shock 0.2 cell from its place |
| `densegas.order = 2`        | 0.24 %          | 0.49 %              | constant state within 0.03 %   |
| `densegas.init.dam_depth=0` | 0.46 %          | 0.39 %              | no gas beyond the exact front at 93.8 m; no negative depth |

The depth errors are fractions of the depth step (of the deep side when the
other is empty). The summed depth is the same in the first and the last
plotfile to round-off. With g in place of g' the shock would be at 79.3 m.

The front at 93.8 m is that of this model, which sets no condition at the
edge of the cloud. A real gas front is held back by the air ahead of it and
moves 2 to 3 times more slowly (`Docs/sphinx_doc/Theory.rst`). The dry-ground
runs check the solver against the model, not the model against a gas cloud.

On 1, 2 and 4 ranks every value of both plotfiles is the same.

## CTest

| Test                           | Ranks   | Checks                                              |
|--------------------------------|---------|-----------------------------------------------------|
| `dam_break_x_np1`, `_np2`, `_np4` | 1, 2, 4 | the exact solution at g' = 4.905 m/s2 (bounds 2 %, 0.5 %, 1 cell) |
| `dam_break_x_np2_same_as_np1`, `dam_break_x_np4_same_as_np1` | 1 | every value, the time and the step equal those of the 1-rank run (need MPI) |
| `dam_break_y_np1`, `dam_break_y` | 1, 2 | the same along y, deep side at high y               |
| `dam_break_x_second_order_np1`, `dam_break_x_second_order` | 1, 2 | `densegas.order = 2`: L1 error at most 0.7 % |
| `dam_break_dry_x`              | 2       | Ritter's solution; no gas beyond the front          |
| `dam_break_dry_x_no_tolerance` | 1       | `densegas.dry_depth = 0`: a trace ahead of the front |
| `dam_break_x_gravity_keys`     | 1       | gravity 13.08, air 1.2, gas 4.8 (ratio 4): g' = 9.81 m/s2, state at 5 s |
| `dam_break_first_step_cfl`, `dam_break_first_step_cfl_one` | 1 | the first step at `densegas.cfl = 0.25` and at 1, in closed form |
| `steps_max_step_plot_int`, `steps_max_step_zero`, `steps_stop_time_zero`, `steps_dam_at_last_centre` | 1 | which plotfiles are written, and nothing else; the dam at the last cell centre |

```bash
ctest -R "dam_break|steps_"
```
