Theory
======

The layer
---------

A gas heavier than air lies on the ground as a layer of depth :math:`h` that
moves with the depth-averaged velocity :math:`\mathbf{u} = (u, v)`. In this
version the layer has one density :math:`\rho_g` everywhere, the air above it
has the density :math:`\rho_a` and is at rest, the ground is flat, and no air
is mixed into the layer.

**Why a reduced gravity.** The layer is thin, so the pressure in it is
hydrostatic. At a height :math:`z` above the ground, inside the layer, the
pressure exceeds that of the air at the same height beside the layer by

.. math::

   p - p_a = (\rho_g - \rho_a) \, g \, (h - z).

Only this excess moves the layer, because the air's own pressure is the same
on both sides. Its integral over the depth is
:math:`\tfrac{1}{2} (\rho_g - \rho_a) g h^2`. The mass it moves is that of the
layer, :math:`\rho_g h` per unit area. Dividing the momentum balance by
:math:`\rho_g` gives

.. math::

   \frac{\partial h}{\partial t} + \nabla \cdot (h \mathbf{u}) = 0,
   \qquad
   \frac{\partial (h \mathbf{u})}{\partial t}
   + \nabla \cdot \left( h \mathbf{u} \otimes \mathbf{u} \right)
   + \nabla \left( \tfrac{1}{2} g' h^2 \right) = 0,
   \qquad
   g' = g \, \frac{\rho_g - \rho_a}{\rho_g}.

**What this is.** These are the shallow-water equations with :math:`g'` in
place of :math:`g`. Waves on the layer travel at :math:`\sqrt{g' h}`.

**What is left out.** The air that the layer pushes aside also has to move.
For a layer much thinner than the air above it, that adds little to the mass
in motion, and it is neglected here. Models that divide by :math:`\rho_a`
instead (the Boussinesq form) agree with this one when the two densities are
close; for carbon dioxide at 15 °C they differ by a factor
:math:`\rho_g / \rho_a` of about 1.5 in :math:`g'`. Mixing of air into the
layer, which lowers :math:`\rho_g` with time, wind, friction and terrain are
later work.

The solver
----------

The equations are solved by FLUME's shallow-water solver, built from
``Submodules/FLUME`` and given :math:`g'` as its gravity: HLLC fluxes on the
cell faces from the hydrostatic reconstruction, a limit on the outflow of a
cell that keeps the depth at or above zero, and a forward-Euler step
(``densegas.order = 1``) or piecewise-linear reconstruction with the minmod
limiter and a two-stage step (``densegas.order = 2``). FLUME's documentation
describes the scheme and its verification. The four sides of the domain are
walls.

The time step is

.. math::

   \Delta t = \frac{C}{\max \left( \dfrac{|u| + \sqrt{g' h}}{\Delta x}
   + \dfrac{|v| + \sqrt{g' h}}{\Delta y} \right)},

with :math:`C` from ``densegas.cfl`` and the maximum over the cells deeper
than ``densegas.dry_depth``. Without gas, nothing limits the step and one step
reaches ``densegas.stop_time``.

Verification
------------

``Tests/DamBreak`` compares a dam break of a gas twice as dense as the air
with the exact solution of the shallow-water dam break at
:math:`g' = g / 2`. See :doc:`Testing`.
