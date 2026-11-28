Testing
=======

Running the tests
-----------------

.. code-block:: bash

   ctest --test-dir build-rel --output-on-failure

Every test runs in its own directory, ``<build>/Tests/run/<name>``, which is
removed and made again at the start of the test. The runs write nothing into
the source tree; Python may cache the check scripts it imports beside them, in
folders git ignores. ``Tests/run_case.py`` runs the executable and then the check; the
test fails if either fails.

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Label
     - Tests
   * - ``regression``
     - Runs of the executable whose output is checked against pinned numbers.
   * - ``abort``
     - Runs that must stop with a non-zero exit code and a message naming the
       input.

Select a label with ``ctest -L <label>``.

Current tests
-------------

``skeleton_np1``, ``skeleton_np2``, ``skeleton_np4``
   ``Tests/Skeleton/inputs`` on 1, 2 and 4 MPI ranks: 48 by 32 cells of 2 m on
   [-10, 86] by [5, 69] m, in 6 boxes of at most 16 cells, written to
   ``skel00000``. Every optional key of the grid and the output has a value
   that is not its default.
   ``Tests/check_plotfile.py`` reads the plotfile's headers and checks the
   five field names, the domain, the cell size, Cartesian coordinates, that the
   boxes are cell-centred, have no ghost cells and cover every cell once, that every field is zero in every box, and that the boxes were written
   to as many data files as the run has ranks. Without MPI only the 1-rank
   test is registered.

   The check compares the cell size with a relative tolerance of 1e-12 and the
   corners with 1e-12 of the domain extent. The pinned numbers are exact in
   single and double precision. The fields are read from the minima and maxima
   in the plotfile's header, not from the data files.

``skeleton_defaults``
   ``Tests/Skeleton/inputs_defaults`` gives only the required keys: 128 by 65
   cells. The check pins the defaults: lower corner at the origin, 4 boxes
   (``densegas.max_grid_size = 64``) and the plotfile name ``plt00000``.

``skeleton_parmparse_verbose``, ``skeleton_unused_allowed``
   The first deck again, on 1 rank, with ``amrex.parmparse.verbose=1``, which
   must not stop the run, and with a key nothing reads together with
   ``amrex.abort_on_unused_inputs=0``, which must let the run finish.

``dam_break_x_np1``, ``_np2``, ``_np4``, ``dam_break_y_np1``, ``dam_break_y``
   ``Tests/DamBreak/inputs``: a layer at rest, 2 m deep below x = 50 m and 1 m
   deep beyond, of a gas twice as dense as the air, so
   :math:`g' = 9.81 \times (2.45 - 1.225) / 2.45 = 4.905` m/s\ :sup:`2`. The
   state at 7 s is compared with the exact solution of the shallow-water dam
   break at that :math:`g'` (a rarefaction, a constant state of depth 1.4538 m
   and velocity 0.9233 m/s, and a shock at 2.9579 m/s) by FLUME's
   ``Tests/check_dam_break.py``, run from the submodule. The bounds are FLUME's
   for the same case in water: L1 error at most 2 % of the depth step and of
   the discharge scale, the constant state within 0.5 %, the shock within one
   cell, and the summed depth unchanged to round-off. With :math:`g` in place
   of :math:`g'` the shock would be 34 cells from its place. The 7 boxes give
   2 and 4 ranks unequal shares. ``dam_break_y`` runs along y with the deep
   side at high y, on 2 ranks and, as ``dam_break_y_np1``, on 1.

``dam_break_x_np2_same_as_np1``, ``dam_break_x_np4_same_as_np1``
   FLUME's ``Tests/compare_plotfiles.py`` reads the plotfiles the tests above
   left: every value of every cell, the time and the step on 2 and on 4 ranks
   equal those on 1 rank. CTest runs the three dam-break tests first when
   these are selected alone. They need MPI.

``dam_break_x_second_order_np1``, ``dam_break_x_second_order``
   The same on 1 and on 2 ranks with ``densegas.order = 2`` and an L1 bound of 0.7 %, which the
   first-order scheme does not meet (0.80 % and 1.58 %; second order gives
   0.24 % and 0.49 %).

``dam_break_dry_x``, ``dam_break_dry_x_no_tolerance``
   No gas beyond the dam: Ritter's solution, with the front at 93.8 m at 7 s.
   No depth is negative and, with the default ``densegas.dry_depth``, none is
   above zero beyond the exact front. With ``densegas.dry_depth = 0`` a trace
   runs ahead, above zero and below 1e-11 of the depth.

``dam_break_x_gravity_keys``
   ``densegas.gravity``, ``densegas.ambient_density`` and
   ``densegas.gas_density`` all away from their defaults, with a gas 4 times
   as dense as the air: :math:`g' = 13.08 \times (4.8 - 1.2) / 4.8 = 9.81`
   m/s\ :sup:`2`; the state at 5 s is checked at that value. At the density
   ratio 2 of the deck, :math:`(\rho_g - \rho_a) / \rho_g`,
   :math:`\rho_a / \rho_g` and half of :math:`(\rho_g - \rho_a) / \rho_a` are
   all 1/2; at the ratio 4 the other forms give 3.27 and 39.24
   m/s\ :sup:`2`.

``dam_break_first_step_cfl``, ``dam_break_first_step_cfl_one``
   One step at ``densegas.cfl = 0.25`` from the dry-side dam, and one at the
   largest value allowed, 1. The time after the step and the two cells beside
   the dam are checked against their closed form at :math:`g'`.

``steps_*``
   ``Tests/check_files.py`` lists the run directory, which must hold the
   expected plotfiles and nothing else (no log, no checkpoint): steps 0, 2 and 3
   with ``densegas.max_step = 3`` and ``densegas.plot_int = 2``; one plotfile
   with ``max_step = 0`` or ``stop_time = 0``; one step that lands on
   ``stop_time`` in a domain without gas. ``steps_dam_at_last_centre`` puts
   the dam at the centre of the last cell, the largest position allowed.

``abort_*``
   One test per check in :doc:`Inputs`: missing keys, wrong numbers of values,
   values outside the range (including integers that would wrap), corners that
   are not finite, not ordered, too large, or too close for the cell size, too
   many boxes, an unknown key in the ``densegas`` namespace and an unused key in
   another namespace, with and without ``amrex.verbose=0``. For the layer:
   steps without a stop time and without gas above the dry depth, and a depth
   too large for the flux. A single-precision build adds six: corners that are
   the same number once stored; a corner, a depth, a stop time and a reduced
   gravity that are finite as typed but not once stored; and a ``cfl`` that
   is 0 once stored.

Every run gets ``amrex.fpe_trap_invalid=1 amrex.init_snan=1 fab.do_initval=1
amrex.the_arena_init_size=0``, so an array value that was never set is a
signalling NaN and not zero.

A double-precision build with MPI registers 89 tests. Without MPI the 2-rank
and 4-rank tests and the two comparisons between ranks are not registered
(80); single precision adds the six tests above (86, the count of the
single-precision CI job). The dry-ground dam break at the default dry depth
runs on 2 ranks only. The wrong-type values that AMReX's parser stops are not
tested.

Changes that tests must catch
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Each change below was made to the code, one at a time, in a double-precision
build with MPI. Every one made at least one test fail; the table names one.

.. list-table::
   :header-rows: 1
   :widths: 55 45

   * - Change
     - A test that fails
   * - g' with the air's density in the denominator
     - every dam-break test
   * - g' as g times air density over gas density
     - ``dam_break_x_gravity_keys``
   * - gravity itself handed to FLUME
     - every dam-break test
   * - cfl not handed to FLUME
     - ``dam_break_first_step_cfl``
   * - order not handed to FLUME
     - ``dam_break_x_second_order``
   * - dry_depth not handed to FLUME
     - ``dam_break_dry_x_no_tolerance``
   * - plot_int not handed to FLUME
     - ``steps_max_step_plot_int``
   * - init.dam_direction not handed to FLUME
     - ``dam_break_y``
   * - init.dam_depth not handed to FLUME
     - ``dam_break_x_np1``
   * - one step more than max_step
     - ``steps_max_step_zero``
   * - stop_time not the target of the last step
     - ``steps_no_gas``
   * - logs on
     - ``steps_max_step_plot_int``
   * - gas_density equal to ambient_density accepted
     - ``abort_gas_density_equal``
   * - cfl up to 2 accepted
     - ``abort_cfl_above_one``
   * - cfl = 1 rejected
     - ``dam_break_first_step_cfl_one``
   * - cfl up to 1 accepted at order 2
     - ``abort_cfl_second_order``
   * - cfl at order 2 compared once stored
     - ``abort_cfl_second_order_as_typed``
   * - dam at the first cell centre accepted
     - ``abort_dam_position_low``
   * - dam at the last cell centre rejected
     - ``steps_dam_at_last_centre``
   * - reduced gravity below the normal range accepted
     - ``abort_reduced_gravity_too_small``
   * - negative dry_depth accepted
     - ``abort_dry_depth_negative``
   * - max_step without gas not checked
     - ``abort_max_step_no_gas``
   * - gas at exactly dry_depth counted as gas
     - ``abort_max_step_gas_at_dry_depth``
   * - limit on the depths removed
     - ``abort_init_depth_too_large``
   * - limit not applied to init.dam_depth
     - ``abort_dam_depth_too_large``

The two comparisons between ranks have no such change behind them: they
were shown to fail against a run with gravity changed in its eleventh digit.

Adding a test
-------------

``Tests/CMakeLists.txt`` has two helpers.

.. code-block:: cmake

   densegas_add_regtest(<name> NPROCS <n> INPUTS <file> [ARGS <key=value>...]
                     CHECK <command and its arguments>)

   densegas_add_abort_test(<name> EXPECT <regular expression> ARGS <key=value>...)

The check command runs in the test's directory. A new test is first shown to
fail against the defect it guards or against a one-line change to the code,
and only then committed.

Continuous integration
----------------------

Three workflows run on every pull request to ``development``.

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Workflow
     - Jobs
   * - ``ci.yml``
     - GCC and Clang with MPI, and GCC Debug with AMReX's
       testing mode: build with warnings as errors, then every test. No MPI
       with single precision: build and the 1-rank tests. CUDA, HIP and SYCL:
       compile only, because the hosted runners have no GPU.
   * - ``style.yml``
     - ``codespell``, no tabs, no trailing whitespace, and ``actionlint`` on
       the workflow files.
   * - ``docs.yml``
     - This documentation, with warnings as errors.
