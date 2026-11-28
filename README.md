# dense-gas

dense-gas will be a two-dimensional shallow-layer solver for heavy gas clouds on
the ground, for the
[Energy Research and Forecasting (ERF)](https://github.com/erf-model/ERF)
atmospheric code, built on [AMReX](https://github.com/AMReX-Codes/amrex).
A gas that is heavier than air spreads over the ground as a thin layer.
dense-gas will model the layer with depth-averaged (shallow-layer) equations:
the shallow-water form with a reduced gravity, plus the mixing of air into the
layer. It will solve them on a fine 2D grid and hand the diluted gas to ERF's
three-dimensional transport.

The name is a working name.

## Status

There is no solver yet. The executable, `densegas`, reads an inputs file,
builds the grid and writes one plotfile in which the depth of the gas layer is
zero. The repository holds the build system, the test harness, the continuous
integration and the documentation shell.

## Planned scope

- **Phase 0.** Repository skeleton and the solver core of
  [FLUME](https://github.com/erf-model/FLUME) (HLLC flux with hydrostatic
  reconstruction, wetting and drying, rasters, restart).
- **Phase 1: carbon dioxide.** Treated as an isothermal dense gas (a release at
  ambient temperature): layer depth, momentum
  and gas mass with reduced gravity; entrainment of air; sources; terrain and
  building footprints; wind from ERF; the hand-off of diluted gas to an ERF
  scalar. Validation against field trials.
- **Phase 2: liquefied natural gas (LNG).** A cold cloud with an energy
  equation, heat from the ground, humidity, pool spread and boil-off,
  impoundments, and outputs and validation cases of the kind used in the
  vapor-dispersion review of an LNG terminal.

Not planned in these phases: chlorine and flashing jet releases, thermal
radiation from pool fires, and feedback of the cloud's weight on ERF's flow.

## Layout

| Path                | Contents                                                        |
| ------------------- | --------------------------------------------------------------- |
| `Source`            | dense-gas's sources.                                            |
| `Tests`             | Test decks, the test runner and the check scripts.              |
| `Docs/sphinx_doc`   | The documentation (Sphinx).                                     |
| `.github/workflows` | Continuous integration: builds and tests, style, documentation. |
| `Submodules/ERF`    | ERF, pinned to a commit. AMReX comes through ERF.               |

dense-gas uses ERF the way FLUME, [GALE](https://github.com/erf-model/GALE) and
[FLARE](https://github.com/erf-model/FLARE) do: ERF is a submodule, dense-gas
holds only its own files, and every change dense-gas needs in ERF goes to ERF
as a pull request.

## Building and testing

dense-gas needs CMake 3.25 or newer, a C++20 compiler and, for the tests,
Python 3. MPI is optional and on by default. Two submodules are needed: ERF,
and the AMReX that ERF pins.

```bash
git clone https://github.com/hgopalan/dense-gas.git
cd dense-gas
git submodule update --init Submodules/ERF
git -C Submodules/ERF submodule update --init --depth 1 Submodules/AMReX
cmake -S . -B build-rel -DCMAKE_BUILD_TYPE=Release
cmake --build build-rel -j 8
ctest --test-dir build-rel --output-on-failure
```

## Acknowledgements

The build, test and input-checking skeleton, and later the solver core, come
from FLUME, written for the ERF project. The licence and copyright files are
ERF's, as in FLUME.

## Licence

See `LICENSE.md` and `copyright.txt`.
