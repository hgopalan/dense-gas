#include "DG_Inputs.H"
#include "DG_Run.H"

#include <AMReX.H>
#include <AMReX_ParmParse.H>

#include <string>

namespace {

// A key that nothing read stops the run when it ends, unless the user sets
// amrex.abort_on_unused_inputs = 0. This catches a misspelled namespace
// (densgas.n_cell) and AMReX keys dense-gas does not use (geometry.prob_lo), which
// the check of the densegas namespace cannot see. The default is set before
// AMReX reads it, because AMReX stores its own default, 0, in the table.
// dense-gas makes the check itself, so the keys are named whatever
// amrex.verbose is. It comes after the
// run because AMReX reads some of its keys only when they are first needed
// (DistributionMapping.strategy, for one).
void
set_amrex_defaults ()
{
    amrex::ParmParse pp("amrex");
    if (!pp.contains("abort_on_unused_inputs")) {
        pp.add("abort_on_unused_inputs", 1);
    }
}

void
check_unused_inputs ()
{
    int abort_on_unused = 1;
    amrex::ParmParse("amrex").query("abort_on_unused_inputs", abort_on_unused);
    if (abort_on_unused != 0 && amrex::ParmParse::hasUnusedInputs()) {
        std::string msg = "Key(s) that nothing read (amrex.abort_on_unused_inputs = 0 turns "
                          "this check off):";
        for (const auto& s : amrex::ParmParse::getUnusedInputs()) {
            msg += "\n  ";
            msg += s;
        }
        amrex::Abort(msg);
    }
}

} // namespace

int
main (int argc, char* argv[])
{
    amrex::Initialize(argc, argv, set_amrex_defaults);
    // AMReX reads amrex.parmparse.verbose only inside its own report of unused
    // keys, so without this call the key itself would count as unused.
    amrex::ignore_unused(amrex::ParmParse::Verbose());
    {
        const densegas::Inputs in = densegas::read_inputs();
        densegas::run(in);
        check_unused_inputs();
    }
    amrex::Finalize();
    return 0;
}
