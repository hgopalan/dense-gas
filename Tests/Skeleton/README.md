# Skeleton

## Purpose

Checks reading the inputs, building the grid and writing a plotfile, in a run
without gas and without a step. Every field of the plotfile is zero. One more
test, `steps_no_gas`, takes one step to a stop time with the same deck.

## Files

| File              | Contents                                                              |
|-------------------|-----------------------------------------------------------------------|
| `inputs`          | 48 x 32 cells on [-10, 86] x [5, 69] m, boxes of at most 16 cells, plotfile prefix `skel` |
| `inputs_defaults` | 128 x 65 cells on [0, 320] x [0, 162.5] m; every optional key left at its default |

The check script, `Tests/check_plotfile.py`, and the driver, `Tests/run_case.py`,
are shared by all cases and stay in `Tests/`.

## Data

None. The case uses no external data.

## How to run

From a build directory:

```bash
./densegas ../Tests/Skeleton/inputs
```

```bash
python3 ../Tests/check_plotfile.py skel00000 --n-cell 48 32 --prob-lo -10 5 --prob-hi 86 69 --dx 2 2 --max-grid-size 16 --n-boxes 6 --n-files 1 --var depth --value 0
```

## Expected Results

- `inputs`: 6 boxes of 2 m cells in `skel00000`; one data file per MPI rank
  that owns a box; the five fields (`depth`, `discharge_x`, `discharge_y`,
  `bed_elevation`, `surface_elevation`) are 0 in every box.
- `inputs_defaults`: 4 boxes of 2.5 m cells in `plt00000`, which pins the
  default `densegas.max_grid_size` of 64.

The numbers follow from the inputs: cell size `(prob_hi - prob_lo) / n_cell`,
boxes `ceil(n_cell_x / max_grid_size) * ceil(n_cell_y / max_grid_size)`.

## CTest

| Test                         | Ranks   | Checks                                                   |
|------------------------------|---------|----------------------------------------------------------|
| `skeleton_np1`, `_np2`, `_np4` | 1, 2, 4 | grid, plotfile headers, number of data files (`_np2` and `_np4` need MPI) |
| `skeleton_defaults`          | 1       | the defaults                                             |
| `skeleton_parmparse_verbose` | 1       | `amrex.parmparse.verbose=1` does not stop the run        |
| `skeleton_unused_allowed`    | 1       | `amrex.abort_on_unused_inputs=0` lets an unread key pass |
| `steps_no_gas`               | 1       | `densegas.stop_time=2.5` without gas: one step to 2.5 s; the run directory holds only `skel00000` and `skel00001` |

```bash
ctest -R "skeleton|steps_no_gas"
```
