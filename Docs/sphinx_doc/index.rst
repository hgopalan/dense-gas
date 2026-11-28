dense-gas
=========

dense-gas is a two-dimensional shallow-layer solver for heavy gas clouds on
the ground, for the
`Energy Research and Forecasting (ERF) <https://github.com/erf-model/ERF>`__
atmospheric code, built on `AMReX <https://github.com/AMReX-Codes/amrex>`__.
The name is a working name.

**Status.** The executable advances a layer of gas of one density on flat
ground, between walls, with the shallow-water solver of
`FLUME <https://github.com/erf-model/FLUME>`__ and the reduced gravity of the
layer. There is no mixing with air, no source, no terrain, no wind and no
restart yet.

The plan is a stand-alone code first, which uses AMReX and FLUME only, with
carbon dioxide as an isothermal dense gas. A build with ERF, with wind from ERF and a hand-off of
diluted gas to ERF, comes after that, and liquefied natural gas after carbon
dioxide. ERF is already a submodule of this repository, because the stand-alone
build takes AMReX from the commit ERF pins.

The solver, and the build, test and input-checking skeleton, come from FLUME,
written for the ERF project. FLUME is a submodule; dense-gas holds no copy of
its sources.

.. toctree::
   :maxdepth: 2
   :caption: Contents

   Building
   Inputs
   Theory
   Testing
