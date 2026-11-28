#ifndef DG_RUN_H_
#define DG_RUN_H_

#include "DG_Inputs.H"

namespace densegas {

//! The run: build the gas layer the inputs describe (DG_Layer.H) and advance it.
void run (const Inputs& in);

} // namespace densegas

#endif
