#ifndef DG_LAYER_H_
#define DG_LAYER_H_

#include "DG_Inputs.H"

#include <FLUME_Flood.H>
#include <FLUME_Inputs.H>

#include <AMReX_Geometry.H>
#include <AMReX_MultiFab.H>

namespace densegas {

/**
 * The inputs FLUME's shallow-water solver runs the gas layer with: the grid,
 * the time control and the scheme of `in`, flat ground at elevation 0, walls on
 * every side, and the reduced gravity of the layer in place of gravity. FLUME's
 * rain, infiltration, drains, friction, logs and checkpoints are off.
 *
 * FLUME checks its inputs when it reads them from a file. Here they are set
 * from values read_inputs() has checked to the same ranges.
 */
flume::Inputs flume_inputs (const Inputs& in);

/**
 * The gas layer on one level: a layer of uniform density on flat ground.
 *
 * With no mixing, the depth h and the discharge h u of such a layer follow the
 * shallow-water equations with the reduced gravity g' (reduced_gravity(),
 * DG_Inputs.H) in place of g. The layer is advanced by FLUME's solver
 * (Submodules/FLUME, flume::Flood): HLLC fluxes from the hydrostatic
 * reconstruction, the limit that keeps the depth at or above zero, and the
 * one- or two-stage step. The grid is two-dimensional: nx by ny cells and one
 * cell in z.
 */
class Layer
{
public:
    //! Build the grid and the initial state.
    explicit Layer (const Inputs& in);

    //! Write the first plotfile, step until densegas.stop_time or
    //! densegas.max_step, and write the last plotfile. The plotfiles are
    //! FLUME's: depth, discharge_x, discharge_y, bed_elevation (the ground)
    //! and surface_elevation (the top of the layer).
    void evolve ();

    [[nodiscard]] double time () const { return m_flood.time(); }
    [[nodiscard]] int step () const { return m_flood.step(); }
    //! Depth, m, and discharge in x and y, m2/s (flume::State).
    [[nodiscard]] const amrex::MultiFab& state () const { return m_flood.state(); }
    [[nodiscard]] const amrex::Geometry& geom () const { return m_flood.geom(); }

private:
    Inputs m_in;
    flume::Flood m_flood;
};

} // namespace densegas

#endif
