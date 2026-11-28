Inputs
======

dense-gas reads an AMReX inputs file, given as the first argument. Keys can also be
given or overridden on the command line:

.. code-block:: bash

   mpiexec -n 4 ./densegas inputs densegas.max_grid_size=32

All of dense-gas's keys are in the ``densegas`` namespace. Every key has a range check
that stops the run with a message naming the key; no value is clamped. A key in
the ``densegas`` namespace that dense-gas does not know also stops the run at start-up,
so a misspelled key is not ignored.

A key in any other namespace that nothing reads (``densgas.n_cell``, or an AMReX
key dense-gas does not use, such as ``geometry.prob_lo``) is named and stops the
run when it ends, after the output is written. The key is named whatever
``amrex.verbose`` is. ``amrex.abort_on_unused_inputs = 0`` turns the check off.

Some AMReX keys are read only in some builds: ``amrex.omp_threads`` with
OpenMP, ``device.*`` and ``amrex.max_gpu_streams`` with a GPU backend,
``tiny_profiler.*`` with profiling. In a build that does not read such a key,
the key stops the run in the same way.

``amrex.parmparse.verbose = 1`` lists the keys as they are read and can be
used with the check on.

A value of the wrong type (text for a number, ``1.5`` for an integer) is
stopped by AMReX's parser. Its message shows the value and may not name the
key. The parser accepts expressions, so ``1e3`` is a valid integer and ``16/2``
a valid number.

.. list-table::
   :header-rows: 1
   :widths: 24 12 14 50

   * - Key
     - Type
     - Default
     - Meaning and allowed values
   * - ``densegas.n_cell``
     - 2 integers
     - required
     - Number of cells in x and y. Each must be from 1 to 536870912
       (2\ :sup:`29`).
   * - ``densegas.prob_lo``
     - 2 reals
     - ``0 0``
     - Lower corner of the domain in x and y, in metres. Must be finite.
   * - ``densegas.prob_hi``
     - 2 reals
     - required
     - Upper corner of the domain in x and y, in metres. Must be finite and
       greater than ``densegas.prob_lo`` in both directions. See the two checks
       below the table.
   * - ``densegas.max_grid_size``
     - integer
     - ``64``
     - Largest box edge, in cells, in x and y. Must be from 1 to 2147483647.
       With ``densegas.n_cell`` it must give at most 2147483647 boxes; see
       below the table.
   * - ``densegas.plot_file``
     - string
     - ``plt``
     - Plotfile name prefix. Must not be empty. The plotfile of step 0 is
       ``<prefix>00000``. The prefix may hold a path, relative to the run
       directory or absolute; missing directories are made.

The keys that take two values stop the run when given any other number of
values, and so do the keys that take one.

Two more checks use ``densegas.prob_lo``, ``densegas.prob_hi`` and ``densegas.n_cell``
together, in each direction:

* The corners must be at most one eighth of the largest floating-point number
  in magnitude (about 2.2e307 in double precision, about 4.25e37 in single).
* The cell size, ``(prob_hi - prob_lo) / n_cell``, must be a normal
  floating-point number and at least machine epsilon times the larger corner
  in magnitude. Below that, neighbouring cell edges can be the same number. In
  double precision the limit is about 1e-9 m at coordinates of 4.4e6 m. In
  single precision it is about 0.5 m there.

The number of boxes, ``ceil(n_cell_x / max_grid_size) * ceil(n_cell_y /
max_grid_size)``, must be at most 2147483647, because AMReX numbers the boxes
with an integer. A run above that stops with a message naming both keys. There
is no check against the memory of the machine: a grid within these limits can
still ask for more cells or boxes than memory holds.

Single precision and large coordinates
--------------------------------------

The corners are compared as typed and then stored in the precision of the
build. Two corners that differ as typed but are the same number once stored
stop the run with a message that says so. In single precision a
corner at UTM-size coordinates is rounded to the nearest representable number,
which is 0.5 m apart at 4.4e6 m: ``4400123.37`` becomes ``4400123.5``. The cell
size then differs from the one requested. Use double precision, or corners near
the origin, when this matters.

Output
------

The run writes one AMReX plotfile, ``<prefix>00000``, with one variable. If a
plotfile of that name exists, AMReX first renames it to
``<prefix>00000.old.<number>``.

.. list-table::
   :header-rows: 1
   :widths: 20 20 60

   * - Variable
     - Unit
     - Meaning
   * - ``depth``
     - m
     - Depth of the gas layer. Zero everywhere until the solver exists.

The plotfile is three-dimensional with one cell in z. Its z extent, 0 to 1 m,
carries no meaning.
