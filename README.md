# dense-gas

dense-gas is a two-dimensional shallow-layer solver for heavy gas clouds on the
ground, for the
[Energy Research and Forecasting (ERF)](https://github.com/erf-model/ERF)
atmospheric code, built on [AMReX](https://github.com/AMReX-Codes/amrex).
A gas that is heavier than air spreads over the ground as a thin layer. The
layer obeys the shallow-water equations with a reduced gravity, and it mixes
with the air above it. dense-gas solves these equations on a fine 2D grid and
hands the diluted gas to ERF's three-dimensional transport.

The name is a working name.

## Status

Nothing runs yet. This commit holds the README, the licence and ERF as a
submodule.

## Planned scope

- **Phase 0.** Repository skeleton and the solver core of
  [FLUME](https://github.com/erf-model/FLUME) (HLLC flux with hydrostatic
  reconstruction, wetting and drying, rasters, restart).
- **Phase 1: carbon dioxide.** An isothermal dense gas: layer depth, momentum
  and gas mass with reduced gravity; entrainment of air; sources; terrain and
  building footprints; wind from ERF; the hand-off of diluted gas to an ERF
  scalar. Validation against field trials.
- **Phase 2: liquefied natural gas (LNG).** A cold cloud with an energy
  equation, heat from the ground, humidity, pool spread and boil-off,
  impoundments, and the outputs and validation that the vapor-dispersion
  review of an LNG terminal asks for.

Not planned in these phases: chlorine and flashing jet releases, thermal
radiation from pool fires, and feedback of the cloud's weight on ERF's flow.

## Layout

| Path             | Contents                                       |
| ---------------- | ---------------------------------------------- |
| `Submodules/ERF` | ERF, pinned to a commit. AMReX comes through ERF. |

dense-gas uses ERF the way FLUME, [GALE](https://github.com/erf-model/GALE) and
[FLARE](https://github.com/erf-model/FLARE) do: ERF is a submodule, dense-gas
holds only its own files, and every change dense-gas needs in ERF goes to ERF
as a pull request.

## Acknowledgements

The build, test and input-checking skeleton, and later the solver core, come
from FLUME, written for the ERF project. The licence and copyright files are
ERF's, as in FLUME.

## Licence

See `LICENSE.md` and `copyright.txt`.
