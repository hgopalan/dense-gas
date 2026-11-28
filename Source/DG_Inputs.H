#ifndef DG_INPUTS_H_
#define DG_INPUTS_H_

#include <AMReX_Array.H>
#include <AMReX_REAL.H>

#include <optional>
#include <string>

namespace densegas {

//! Largest densegas.n_cell in x or y: 2^29. AMReX's space-filling-curve ordering
//! of the boxes needs every box index below 2^29.
inline constexpr int n_cell_max = 536870912;

//! Largest number of boxes: AMReX numbers the boxes with an int.
inline constexpr long long n_boxes_max = 2147483647;

/**
 * The run's inputs, all in the "densegas" namespace of the inputs file.
 *
 * Every key has a range check that aborts with a message naming the key. A key
 * in the "densegas" namespace that no reader asked for also aborts, so a
 * misspelled key cannot be ignored silently. A value of the wrong type (text
 * for a number, 1.5 for an integer) is stopped by AMReX's parser instead.
 */
struct Inputs
{
    //! Number of cells in x and y (densegas.n_cell; required; each 1 to n_cell_max)
    amrex::Array<int, 2> n_cell{{0, 0}};

    //! Lower corner of the domain in x and y, m (densegas.prob_lo; default 0 0; finite)
    amrex::Array<amrex::Real, 2> prob_lo{{amrex::Real(0.0), amrex::Real(0.0)}};

    //! Upper corner of the domain in x and y, m (densegas.prob_hi; required; finite;
    //! > prob_lo; (prob_hi - prob_lo) / n_cell resolvable in amrex::Real)
    amrex::Array<amrex::Real, 2> prob_hi{{amrex::Real(0.0), amrex::Real(0.0)}};

    //! Largest box edge in cells (densegas.max_grid_size; default 64; >= 1; with
    //! n_cell, at most n_boxes_max boxes)
    int max_grid_size = 64;

    //! Plotfile name prefix, which may hold a path (densegas.plot_file; default
    //! "plt"; not empty)
    std::string plot_file = "plt";

    //! Steps between plotfiles (densegas.plot_int; default 0; >= 0). The first
    //! and the last state are always written; 0 writes only those.
    int plot_int = 0;

    //! Time at which the run stops, s (densegas.stop_time; no default; finite,
    //! >= 0, also finite once stored in amrex::Real, as the plotfile header
    //! holds it). In double precision in every build, as the time is.
    std::optional<double> stop_time;

    //! Largest number of steps (densegas.max_step; no default; >= 0). With
    //! neither stop_time nor max_step the run takes no step. The run ends at
    //! whichever of the two comes first. Above 0 and without stop_time, an
    //! initial depth must be above dry_depth: the gas sets the time step.
    std::optional<int> max_step;

    //! CFL number of the time step, with the rates of the two directions added
    //! (densegas.cfl; default 0.5; finite, > 0 and <= 1; <= 0.5 with order = 2)
    amrex::Real cfl = amrex::Real(0.5);

    //! Order of the scheme in space and time (densegas.order; default 1; 1 or 2)
    int order = 1;

    //! Depth at or below which a cell counts as free of gas, m
    //! (densegas.dry_depth; default 1e-6; finite, >= 0)
    amrex::Real dry_depth = amrex::Real(1.0e-6);

    //! Acceleration of gravity, m/s2 (densegas.gravity; default 9.81; finite, > 0)
    double gravity = 9.81;

    //! Density of the air around the cloud, kg/m3 (densegas.ambient_density;
    //! default 1.225; finite, > 0)
    double ambient_density = 1.225;

    //! Density of the gas layer, kg/m3, the same in every cell
    //! (densegas.gas_density; required; finite, > ambient_density)
    double gas_density = 0.0;

    //! Reduced gravity of the layer, m/s2: reduced_gravity() of the three keys
    //! above, stored in the precision of the build. read_inputs() sets it and
    //! aborts unless it is a normal number above 0.
    amrex::Real reduced_gravity = amrex::Real(0.0);

    //! Initial depth of the gas layer, m (densegas.init.depth; no default: the
    //! domain starts without gas; finite, >= 0). The gas starts at rest.
    std::optional<amrex::Real> init_depth;

    //! Coordinate of a dam across the domain, m (densegas.init.dam_position; no
    //! default: no dam; finite; a cell centre on each side; needs init.depth and
    //! init.dam_depth). Cells whose centre is below it start with init.depth,
    //! the others with init.dam_depth.
    std::optional<amrex::Real> init_dam_position;

    //! Initial depth on the high-coordinate side of the dam, m
    //! (densegas.init.dam_depth; finite, >= 0; required with init.dam_position
    //! and only read with it)
    amrex::Real init_dam_depth = amrex::Real(0.0);

    //! Direction the dam position is measured along: 0 for x, 1 for y
    //! (densegas.init.dam_direction; "x" or "y"; default x; needs init.dam_position)
    int init_dam_direction = 0;
};

/**
 * Reduced gravity of a layer of density `gas` under still air of density
 * `ambient`, m/s2: g' = g (gas - ambient) / gas. The pressure in the layer
 * exceeds that of the air beside it by (gas - ambient) g times the height
 * below the top of the layer, and the layer's own mass, gas times depth, is
 * what that force moves.
 */
[[nodiscard]] inline double
reduced_gravity (double gravity, double gas, double ambient)
{
    // The ratio first: it is below 1, so the product cannot overflow where
    // gravity itself does not.
    return gravity * ((gas - ambient) / gas);
}

//! Read and check the "densegas" namespace. Aborts on a bad value or an unknown key.
Inputs read_inputs ();

} // namespace densegas

#endif
