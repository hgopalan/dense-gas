#include "DG_Run.H"
#include "DG_Layer.H"

namespace densegas {

void
run (const Inputs& in)
{
    Layer layer(in);
    layer.evolve();
}

} // namespace densegas
