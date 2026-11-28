#ifndef DG_INPUTS_H_
#define DG_INPUTS_H_

#include <AMReX_Array.H>
#include <AMReX_REAL.H>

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
};

//! Read and check the "densegas" namespace. Aborts on a bad value or an unknown key.
Inputs read_inputs ();

} // namespace densegas

#endif
