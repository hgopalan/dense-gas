#include "DG_Layer.H"

#include <AMReX_Print.H>

namespace densegas {

flume::Inputs
flume_inputs (const Inputs& in)
{
    flume::Inputs f;
    f.n_cell = in.n_cell;
    f.prob_lo = in.prob_lo;
    f.prob_hi = in.prob_hi;
    f.max_grid_size = in.max_grid_size;
    f.plot_file = in.plot_file;
    f.plot_int = in.plot_int;
    f.log_int = 0;
    f.stop_time = in.stop_time;
    f.max_step = in.max_step;
    f.cfl = in.cfl;
    f.order = in.order;
    f.gravity = in.reduced_gravity;
    f.dry_depth = in.dry_depth;
    f.arrival_depth = in.dry_depth;
    // The ground is flat at elevation 0, so the elevation of the top of the
    // layer is its depth.
    f.init_surface_elevation = in.init_depth;
    f.init_dam_position = in.init_dam_position;
    f.init_dam_surface_elevation = in.init_dam_depth;
    f.init_dam_direction = in.init_dam_direction;
    return f;
}

Layer::Layer (const Inputs& in) : m_in(in), m_flood(flume_inputs(in))
{
    amrex::Print() << "dense-gas: reduced gravity " << in.reduced_gravity << " m/s2 (gravity "
                   << in.gravity << " m/s2, gas " << in.gas_density << " kg/m3, air "
                   << in.ambient_density << " kg/m3)\n";
}

void
Layer::evolve ()
{
    // FLUME's sequence for a run (FLUME_Flood.H). The maps and the logs are
    // off, so the two start calls do nothing today.
    m_flood.start_maps();
    m_flood.write_plotfile();
    m_flood.start_logs();
    const bool limited = m_in.max_step.has_value() || m_in.stop_time.has_value();
    if (!limited) {
        amrex::Print() << "Neither densegas.stop_time nor densegas.max_step is set: no step is"
                          " taken\n";
    }
    while (limited && (!m_in.max_step.has_value() || m_flood.step() < *m_in.max_step)
           && (!m_in.stop_time.has_value() || m_flood.time() < *m_in.stop_time)) {
        m_flood.step_to(m_in.stop_time);
    }
    m_flood.finish(true);
}

} // namespace densegas
