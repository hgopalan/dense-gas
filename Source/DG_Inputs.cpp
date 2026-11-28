#include "DG_Inputs.H"

#include <AMReX.H>
#include <AMReX_ParmParse.H>

#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace densegas {

namespace {

//! Abort unless the key holds exactly `want` values.
void
require_count (const amrex::ParmParse& pp, const std::string& key, int want)
{
    const int have = pp.countval(key);
    if (have != want) {
        std::string msg = "densegas.";
        msg += key;
        msg += (want == 2) ? " needs exactly 2 values (x and y); it has "
                           : " needs exactly 1 value; it has ";
        msg += std::to_string(have);
        amrex::Abort(msg);
    }
}

//! Abort unless lo <= v <= hi. The value is read as a long integer, so a
//! value too large for an int does not wrap.
int
checked_int (long long v, long long lo, long long hi, const std::string& key,
             const std::string& where)
{
    if (v < lo || v > hi) {
        std::string msg = "densegas.";
        msg += key;
        msg += " must be >= ";
        msg += std::to_string(lo);
        msg += " and <= ";
        msg += std::to_string(hi);
        msg += where;
        msg += "; it is ";
        msg += std::to_string(v);
        amrex::Abort(msg);
    }
    return static_cast<int>(v);
}

} // namespace

Inputs
read_inputs ()
{
    Inputs in;
    const amrex::ParmParse pp("densegas");
    const char* const dir_name[2] = {"x", "y"};
    // The corners as typed. They are compared in double precision before they
    // are stored in the precision of the build.
    double lo_typed[2] = {0.0, 0.0};

    // n_cell: required, two integers, each in [1, n_cell_max]
    {
        if (!pp.contains("n_cell")) {
            amrex::Abort("densegas.n_cell is required: the number of cells in x and y");
        }
        require_count(pp, "n_cell", 2);
        std::vector<long long> v;
        pp.getarr("n_cell", v);
        for (int d = 0; d < 2; ++d) {
            in.n_cell[d] = checked_int(v[d], 1, n_cell_max, "n_cell", " in x and y");
        }
    }

    // prob_lo: optional, two finite reals
    if (pp.contains("prob_lo")) {
        require_count(pp, "prob_lo", 2);
        std::vector<double> v;
        pp.getarr("prob_lo", v);
        for (int d = 0; d < 2; ++d) {
            const auto stored = static_cast<amrex::Real>(v[d]);
            if (!std::isfinite(v[d]) || !std::isfinite(stored)) {
                amrex::Abort("densegas.prob_lo must be finite in x and y");
            }
            lo_typed[d] = v[d];
            in.prob_lo[d] = stored;
        }
    }

    // prob_hi: required, two finite reals, each above prob_lo
    {
        if (!pp.contains("prob_hi")) {
            amrex::Abort("densegas.prob_hi is required: the upper corner of the domain in x and y, m");
        }
        require_count(pp, "prob_hi", 2);
        std::vector<double> v;
        pp.getarr("prob_hi", v);
        for (int d = 0; d < 2; ++d) {
            const auto stored = static_cast<amrex::Real>(v[d]);
            if (!std::isfinite(v[d]) || !std::isfinite(stored)) {
                amrex::Abort("densegas.prob_hi must be finite in x and y");
            }
            if (!(v[d] > lo_typed[d])) {
                amrex::Abort("densegas.prob_hi must be greater than densegas.prob_lo in x and y");
            }
            // Greater as typed, but not once stored: single precision only.
            if (!(stored > in.prob_lo[d])) {
                std::string msg = "densegas.prob_lo and densegas.prob_hi are the same number in ";
                msg += dir_name[d];
                msg += " in this build's floating-point precision";
                amrex::Abort(msg);
            }
            in.prob_hi[d] = stored;
        }
    }

    // The cell size (prob_hi - prob_lo) / n_cell must be one the precision of
    // the build can tell apart from the coordinates: finite, a normal number,
    // and at least machine epsilon times the largest coordinate. Below that,
    // neighbouring cell edges can fall on the same floating-point number.
    for (int d = 0; d < 2; ++d) {
        const amrex::Real extent = in.prob_hi[d] - in.prob_lo[d];
        const amrex::Real dx = extent / static_cast<amrex::Real>(in.n_cell[d]);
        const amrex::Real big = std::max(std::abs(in.prob_lo[d]), std::abs(in.prob_hi[d]));
        const amrex::Real dx_min = std::max(std::numeric_limits<amrex::Real>::min(),
                                            std::numeric_limits<amrex::Real>::epsilon() * big);
        // Room for prob_hi - prob_lo and for AMReX's own sums of coordinates.
        const amrex::Real big_max = std::numeric_limits<amrex::Real>::max() / amrex::Real(8.0);
        if (big > big_max) {
            std::ostringstream msg;
            msg << "densegas.prob_lo and densegas.prob_hi must be at most " << big_max
                << " in magnitude in x and y";
            amrex::Abort(msg.str());
        }
        if (!(dx >= dx_min)) {
            std::ostringstream msg;
            msg << "densegas.prob_lo, densegas.prob_hi and densegas.n_cell give a cell size in "
                << dir_name[d] << " that this build's floating-point precision cannot resolve: "
                << dx << " m; the smallest it can resolve at these coordinates is " << dx_min
                << " m";
            amrex::Abort(msg.str());
        }
    }

    // max_grid_size: optional, one integer in [1, INT_MAX]
    if (pp.contains("max_grid_size")) {
        require_count(pp, "max_grid_size", 1);
        long long v = 0;
        pp.get("max_grid_size", v);
        in.max_grid_size = checked_int(v, 1, std::numeric_limits<int>::max(), "max_grid_size", "");
    }

    // The number of boxes the two keys give together: each at most 2^29, so
    // the product fits a long integer.
    {
        const long long mgs = in.max_grid_size;
        const long long n_boxes = ((in.n_cell[0] + mgs - 1) / mgs) * ((in.n_cell[1] + mgs - 1) / mgs);
        if (n_boxes > n_boxes_max) {
            std::string msg = "densegas.n_cell and densegas.max_grid_size give ";
            msg += std::to_string(n_boxes);
            msg += " boxes; the most allowed is ";
            msg += std::to_string(n_boxes_max);
            amrex::Abort(msg);
        }
    }

    // plot_file: optional, one string, not empty
    if (pp.contains("plot_file")) {
        require_count(pp, "plot_file", 1);
        pp.get("plot_file", in.plot_file);
        if (in.plot_file.empty()) {
            amrex::Abort("densegas.plot_file must not be empty");
        }
    }

    // A key in the densegas namespace that nothing above read is an error.
    if (amrex::ParmParse::hasUnusedInputs("densegas")) {
        std::string msg = "Unknown key(s) in the densegas namespace:";
        for (const auto& s : amrex::ParmParse::getUnusedInputs("densegas")) {
            msg += "\n  ";
            msg += s;
        }
        amrex::Abort(msg);
    }

    return in;
}

} // namespace densegas
