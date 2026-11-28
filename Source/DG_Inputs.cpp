#include "DG_Inputs.H"

#include <AMReX.H>
#include <AMReX_ParmParse.H>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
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

//! A number in the fewest digits that read back as the same number.
std::string
all_digits (double v)
{
    for (const int digits : {15, 16}) {
        std::ostringstream os;
        os.precision(digits);
        os << v;
        // strtod, not stod: stod throws on a number below the normal range.
        if (std::strtod(os.str().c_str(), nullptr) == v) { return os.str(); }
    }
    std::ostringstream os;
    os.precision(17);
    os << v;
    return os.str();
}

//! The same for a number held in the precision of the build: in single
//! precision 1e-6 reads "1e-06" and not the digits of its double.
std::string
real_digits (amrex::Real v)
{
#ifdef AMREX_USE_FLOAT
    for (const int digits : {6, 7, 8, 9}) {
        std::ostringstream os;
        os.precision(digits);
        os << v;
        if (digits == 9 || std::strtof(os.str().c_str(), nullptr) == v) { return os.str(); }
    }
    return {};
#else
    return all_digits(v);
#endif
}

//! Read one real, if the key is given. Aborts unless it is finite, also once
//! stored in amrex::Real when `as_real`. Returns whether the key is given.
bool
query_finite (const amrex::ParmParse& pp, const std::string& key, double& v, bool as_real)
{
    if (!pp.contains(key)) { return false; }
    require_count(pp, key, 1);
    double typed = 0.0;
    pp.get(key, typed);
    if (!std::isfinite(typed) || (as_real && !std::isfinite(static_cast<amrex::Real>(typed)))) {
        amrex::Abort("densegas." + key + " must be finite; it is " + all_digits(typed));
    }
    v = typed;
    return true;
}

//! Read one integer in [lo, hi], if the key is given. Returns whether it is.
bool
query_int (const amrex::ParmParse& pp, const std::string& key, long long lo, long long hi, int& v)
{
    if (!pp.contains(key)) { return false; }
    require_count(pp, key, 1);
    long long typed = 0;
    pp.get(key, typed);
    v = checked_int(typed, lo, hi, key, "");
    return true;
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

    const int int_max = std::numeric_limits<int>::max();

    // plot_int: optional, one integer >= 0
    query_int(pp, "plot_int", 0, int_max, in.plot_int);

    // stop_time: optional, one finite real >= 0. The time is kept in double
    // precision; the plotfile header holds it in amrex::Real, so it must be
    // finite there too.
    {
        double v = 0.0;
        if (query_finite(pp, "stop_time", v, true)) {
            if (!(v >= 0.0)) {
                amrex::Abort("densegas.stop_time must be >= 0; it is " + all_digits(v));
            }
            in.stop_time = v;
        }
    }

    // max_step: optional, one integer >= 0
    {
        int v = 0;
        if (query_int(pp, "max_step", 0, int_max, v)) { in.max_step = v; }
    }

    // cfl: optional, finite, > 0 and <= 1, compared as typed; above 0 also once
    // stored. order: optional, 1 or 2.
    {
        double v = static_cast<double>(in.cfl);
        if (query_finite(pp, "cfl", v, true)) {
            if (!(v > 0.0 && v <= 1.0)) {
                amrex::Abort("densegas.cfl must be > 0 and <= 1; it is " + all_digits(v));
            }
            in.cfl = static_cast<amrex::Real>(v);
            if (!(in.cfl > amrex::Real(0.0))) {
                amrex::Abort("densegas.cfl must be > 0 once stored in this build's"
                             " floating-point precision, where it is 0; it is "
                             + all_digits(v));
            }
        }
        query_int(pp, "order", 1, 2, in.order);
        // At second order a side of a cell holds up to 1.5 times its depth.
        if (in.order == 2 && !(v <= 0.5)) {
            amrex::Abort("densegas.cfl must be <= 0.5 with densegas.order = 2; it is "
                         + all_digits(v));
        }
    }

    // dry_depth: optional, finite, >= 0
    {
        double v = 0.0;
        if (query_finite(pp, "dry_depth", v, true)) {
            if (!(v >= 0.0)) {
                amrex::Abort("densegas.dry_depth must be >= 0; it is " + all_digits(v));
            }
            in.dry_depth = static_cast<amrex::Real>(v);
        }
    }

    // gravity, ambient_density: optional, finite, > 0. gas_density: required,
    // finite, above ambient_density. Compared as typed, in double precision.
    if (query_finite(pp, "gravity", in.gravity, false) && !(in.gravity > 0.0)) {
        amrex::Abort("densegas.gravity must be > 0; it is " + all_digits(in.gravity));
    }
    if (query_finite(pp, "ambient_density", in.ambient_density, false)
        && !(in.ambient_density > 0.0)) {
        amrex::Abort("densegas.ambient_density must be > 0; it is "
                     + all_digits(in.ambient_density));
    }
    if (!query_finite(pp, "gas_density", in.gas_density, false)) {
        amrex::Abort("densegas.gas_density is required: the density of the gas layer, kg/m3");
    }
    if (!(in.gas_density > in.ambient_density)) {
        amrex::Abort("densegas.gas_density must be greater than densegas.ambient_density ("
                     + all_digits(in.ambient_density) + " kg/m3): the layer is a gas heavier"
                     " than the air around it; it is " + all_digits(in.gas_density));
    }
    {
        const double gp = reduced_gravity(in.gravity, in.gas_density, in.ambient_density);
        in.reduced_gravity = static_cast<amrex::Real>(gp);
        if (!std::isfinite(in.reduced_gravity)
            || !(in.reduced_gravity >= std::numeric_limits<amrex::Real>::min())) {
            amrex::Abort("densegas.gravity, densegas.gas_density and densegas.ambient_density"
                         " give a reduced gravity this build's floating-point precision cannot"
                         " hold as a normal number above 0: " + all_digits(gp) + " m/s2");
        }
    }

    // init.depth: optional, finite, >= 0. Without it the domain has no gas.
    {
        double v = 0.0;
        if (query_finite(pp, "init.depth", v, true)) {
            if (!(v >= 0.0)) {
                amrex::Abort("densegas.init.depth must be >= 0; it is " + all_digits(v));
            }
            in.init_depth = static_cast<amrex::Real>(v);
        }
    }

    // init.dam_position, init.dam_depth, init.dam_direction: a dam
    {
        double v = 0.0;
        if (query_finite(pp, "init.dam_position", v, true)) {
            in.init_dam_position = static_cast<amrex::Real>(v);
        }
        const bool dam = in.init_dam_position.has_value();
        const bool dam_depth = query_finite(pp, "init.dam_depth", v, true);
        if (dam_depth) {
            if (!(v >= 0.0)) {
                amrex::Abort("densegas.init.dam_depth must be >= 0; it is " + all_digits(v));
            }
            in.init_dam_depth = static_cast<amrex::Real>(v);
        }
        const bool dam_direction = pp.contains("init.dam_direction");
        if (dam_direction) {
            require_count(pp, "init.dam_direction", 1);
            std::string s;
            pp.get("init.dam_direction", s);
            if (s == "x") {
                in.init_dam_direction = 0;
            } else if (s == "y") {
                in.init_dam_direction = 1;
            } else {
                amrex::Abort("densegas.init.dam_direction must be x or y; it is " + s);
            }
        }
        if (dam_depth && !dam) {
            amrex::Abort("densegas.init.dam_depth needs densegas.init.dam_position");
        }
        if (dam_direction && !dam) {
            amrex::Abort("densegas.init.dam_direction needs densegas.init.dam_position");
        }
        if (dam && !in.init_depth.has_value()) {
            amrex::Abort("densegas.init.dam_position needs densegas.init.depth: the depth on"
                         " the low-coordinate side of the dam");
        }
        if (dam && !dam_depth) {
            amrex::Abort("densegas.init.dam_position needs densegas.init.dam_depth: the depth on"
                         " the high-coordinate side of the dam");
        }
        if (dam) {
            // A cell is on the low side when its centre is below the dam. Each
            // side must hold a cell, or one of the two depths would not be used.
            const int d = in.init_dam_direction;
            const amrex::Real x = *in.init_dam_position;
            const amrex::Real dx = (in.prob_hi[d] - in.prob_lo[d])
                                   / static_cast<amrex::Real>(in.n_cell[d]);
            const amrex::Real first = in.prob_lo[d] + amrex::Real(0.5) * dx;
            const amrex::Real last = in.prob_lo[d]
                + (static_cast<amrex::Real>(in.n_cell[d] - 1) + amrex::Real(0.5)) * dx;
            if (!(x > first && x <= last)) {
                std::string msg = "densegas.init.dam_position must leave a cell centre on each"
                                  " side of the dam: it must be > ";
                msg += real_digits(first);
                msg += " and <= ";
                msg += real_digits(last);
                msg += " in ";
                msg += dir_name[d];
                msg += "; it is ";
                msg += real_digits(x);
                amrex::Abort(msg);
            }
        }
    }

    // The largest term of the flux is a wave speed times a momentum flux, of
    // the size c^3 h with c = sqrt(g' h). A depth whose c^3 h is within a
    // factor 1024 of the largest number of the build would overflow in the
    // first step.
    {
        const amrex::Real most = std::numeric_limits<amrex::Real>::max() / amrex::Real(1024.0);
        const auto check_depth = [&] (const std::string& key, amrex::Real h) {
            const amrex::Real c = std::sqrt(in.reduced_gravity * h);
            if (!(c * c * c * h <= most)) {
                amrex::Abort("densegas." + key + " is too large for this build's floating-point"
                             " precision: with c = sqrt(reduced gravity * depth), c^3 * depth"
                             " must be at most " + real_digits(most) + " m4/s3; the depth is "
                             + real_digits(h));
            }
        };
        if (in.init_depth.has_value()) { check_depth("init.depth", *in.init_depth); }
        if (in.init_dam_position.has_value()) { check_depth("init.dam_depth", in.init_dam_depth); }
    }

    // Steps without a stop time need gas: the time step is set by the wave
    // speed of the cells deeper than dry_depth, and nothing else limits it.
    if (in.max_step.has_value() && *in.max_step > 0 && !in.stop_time.has_value()) {
        amrex::Real deepest = in.init_depth.value_or(amrex::Real(0.0));
        if (in.init_dam_position.has_value()) { deepest = std::max(deepest, in.init_dam_depth); }
        if (!(deepest > in.dry_depth)) {
            amrex::Abort("densegas.max_step without densegas.stop_time needs gas to set the time"
                         " step: no initial depth (densegas.init.depth, densegas.init.dam_depth)"
                         " is above densegas.dry_depth ("
                         + real_digits(in.dry_depth)
                         + " m). Set densegas.stop_time, or start with gas");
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
