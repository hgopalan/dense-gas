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

Some AMReX keys are read only in some builds: ``device.*`` and
``amrex.max_gpu_streams`` with a GPU backend,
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
   * - ``densegas.plot_int``
     - integer
     - ``0``
     - Steps between plotfiles. Must be from 0 to 2147483647. The first and
       the last state are always written; 0 writes only those.
   * - ``densegas.stop_time``
     - real
     - none
     - Time at which the run stops, in seconds. Must be finite and 0 or more.
       The last step is shortened to end at this time. With
       ``densegas.max_step`` too, the run ends at whichever comes first.
   * - ``densegas.max_step``
     - integer
     - none
     - Largest number of steps. Must be from 0 to 2147483647. With neither
       ``densegas.stop_time`` nor ``densegas.max_step`` the run takes no step.
       Above 0 and without ``densegas.stop_time``, an initial depth must be
       above ``densegas.dry_depth``: the gas sets the time step.
   * - ``densegas.cfl``
     - real
     - ``0.5``
     - CFL number of the time step, with the wave rates of x and y added.
       Must be finite, above 0 and at most 1; at most 0.5 with
       ``densegas.order = 2``.
   * - ``densegas.order``
     - integer
     - ``1``
     - Order of the scheme in space and time: 1 or 2.
   * - ``densegas.dry_depth``
     - real
     - ``1e-6``
     - Depth, in metres, at or below which a cell counts as free of gas and
       passes none on. Must be finite and 0 or more.
   * - ``densegas.gravity``
     - real
     - ``9.81``
     - Acceleration of gravity, in m/s\ :sup:`2`. Must be finite and above 0.
   * - ``densegas.ambient_density``
     - real
     - ``1.225``
     - Density of the air around the cloud, in kg/m\ :sup:`3`. Must be finite
       and above 0. The default is dry air at 15 °C and 1013.25 hPa.
   * - ``densegas.gas_density``
     - real
     - required
     - Density of the gas layer, in kg/m\ :sup:`3`, the same in every cell.
       Must be finite and greater than ``densegas.ambient_density``.
   * - ``densegas.init.depth``
     - real
     - none
     - Initial depth of the gas layer, in metres, at rest. Must be finite and
       0 or more, and small enough for the flux; see below the table. Without
       it the domain starts without gas.
   * - ``densegas.init.dam_position``
     - real
     - none
     - Coordinate of a dam across the domain, in metres. Cells whose centre is
       below it start with ``densegas.init.depth``, the others with
       ``densegas.init.dam_depth``. Must be finite and leave a cell centre on
       each side: above the centre of the first cell and at or below the
       centre of the last, along ``densegas.init.dam_direction``. Needs both
       depths.
   * - ``densegas.init.dam_depth``
     - real
     - required with a dam
     - Initial depth on the high-coordinate side of the dam, in metres. Must
       be finite and 0 or more, with the same upper limit as
       ``densegas.init.depth``. Needs ``densegas.init.dam_position``.
   * - ``densegas.init.dam_direction``
     - ``x`` or ``y``
     - ``x``
     - Direction the dam position is measured along. Needs
       ``densegas.init.dam_position``.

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

The two initial depths have an upper limit that depends on the precision of
the build. With :math:`c = \sqrt{g' h}`, the product :math:`c^3 h`, the size of
the largest term of the flux, must be at most the largest floating-point
number divided by 1024. For carbon dioxide (:math:`g'` = 3.38 m/s\ :sup:`2`)
that is a depth of about 6e121 m in double precision and 7.8e13 m in single.

Reduced gravity
---------------

The layer moves under the reduced gravity

.. math::

   g' = g \, \frac{\rho_g - \rho_a}{\rho_g},

with :math:`g` from ``densegas.gravity``, :math:`\rho_g` from
``densegas.gas_density`` and :math:`\rho_a` from ``densegas.ambient_density``.
The run prints it at start-up. It is computed in double precision and stored
in the precision of the build; a value that is not a normal number above 0
there stops the run with a message naming the three keys. See :doc:`Theory`.


Reals as typed and as stored
----------------------------

The ranges of the reals are checked on the values as typed, in double
precision. ``stop_time``, ``cfl``, ``dry_depth`` and the ``init`` keys must
also be finite once stored in the precision of the build, and ``cfl`` must
still be above 0 there. In single precision ``densegas.cfl = 0.50000001`` with
``densegas.order = 2`` stops the run, although it would be stored as 0.5.

Messages from FLUME
-------------------

The layer is advanced by FLUME's solver. dense-gas checks every key above
before FLUME sees it. A stop inside the solver during the run (a depth that is
not finite, a time step too small to advance the time) prints FLUME's message,
which names FLUME's keys: read ``flume.cfl`` as ``densegas.cfl``,
``flume.dry_depth`` as ``densegas.dry_depth``, ``flume.gravity`` as the reduced
gravity, and ``flume.init.surface_elevation`` and
``flume.init.dam_surface_elevation`` as ``densegas.init.depth`` and
``densegas.init.dam_depth``, and ``flume.stop_time`` as
``densegas.stop_time``. FLUME's start-up lines begin with ``FLUME:``.

One of these messages asks for a key dense-gas does not have. A run with
``densegas.max_step`` and no ``densegas.stop_time`` in which every depth falls
to ``densegas.dry_depth`` or below during the run stops with "No cell has a
wave speed above zero ... set flume.stop_time or flume.max_dt". Set
``densegas.stop_time``; there is no ``densegas.max_dt``. A run that starts
that way is stopped by dense-gas at start-up, with its own key names. A run
that stops inside the solver has already written ``<prefix>00000``.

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

The run writes AMReX plotfiles, ``<prefix><step, at least five digits>``: the first
state, every ``densegas.plot_int`` steps, and the last state. If a plotfile of
a name exists, AMReX first renames it to ``<name>.old.<number>``. The
plotfiles are written by FLUME and carry its five field names.

.. list-table::
   :header-rows: 1
   :widths: 20 20 60

   * - Variable
     - Unit
     - Meaning
   * - ``depth``
     - m
     - Depth of the gas layer.
   * - ``discharge_x``, ``discharge_y``
     - m\ :sup:`2`/s
     - Depth times the layer's velocity in x and y.
   * - ``bed_elevation``
     - m
     - Elevation of the ground. Zero: the ground is flat in this version.
   * - ``surface_elevation``
     - m
     - Elevation of the top of the layer: ground plus depth.

The plotfile is three-dimensional with one cell in z. Its z extent, 0 to 1 m,
carries no meaning.
