#ifndef DG_RUN_H_
#define DG_RUN_H_

#include "DG_Inputs.H"

namespace densegas {

/**
 * The skeleton run: build the grid the inputs describe and write one plotfile
 * that holds the depth of the gas layer, zero everywhere. There is no solver yet.
 *
 * The grid is two-dimensional: nx by ny cells and one cell in z. The z extent
 * of the domain is 0 to 1 m and carries no meaning.
 */
void run (const Inputs& in);

} // namespace densegas

#endif
