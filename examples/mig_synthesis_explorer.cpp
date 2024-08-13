#include <mockturtle/mockturtle.hpp>
#include <mockturtle/networks/mig.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>
#include <lorina/aiger.hpp>
#include <mockturtle/algorithms/node_resynthesis/sop_factoring.hpp>

#include <lorina/diagnostics.hpp>

#include <mockturtle/algorithms/explorer.hpp>


using namespace mockturtle;


int main( int argc, char* argv[] )
{
    if ( argc != 3 )
  {
    std::cout << "[e] Please give exactly two arguments, 1) which is the AIGER file to be optimized 2) output verilog netlist aboslute filepath\n";
    std::cout << "    For example: ./synthesis_mig test.aig out.v\n";
    return -1;
  }
  
  std::cout << "\n\n********** Starting Mokturtle-based MIG Synthesis **********\n";

  std::string in_filename( argv[1] );
  std::string out_filename( argv[2] );
  std::string filename_trimed;
  aig_network aig;

  lorina::text_diagnostics consumer;
  lorina::diagnostic_engine diag( &consumer );
  
  if ( in_filename.size() > 4 && in_filename.substr( in_filename.size() - 4, 4 ) == ".aig" )
  {
    filename_trimed = in_filename.substr( 0, in_filename.size() - 4 );
    if ( lorina::read_aiger( in_filename, aiger_reader( aig ), &diag ) != lorina::return_code::success )
    {
      fmt::print( "[e] Could not read aig input file `{}`\n", in_filename );
      return -1;
    }
    else
    {
      std::cout << "File ";
      std::cout << in_filename;
      std::cout << " has successfully been read.\nProcessing MIG based synthesis ...\n";
    }
  }
  else
  {
    std::cout << "[e] Argument does not end with `.aig` or `.v`\n";
    std::cout << "[i] Usage: ./synthesis_mig [AIGER in_filepath] [VERILOG out_filepath] \n";
    return -1;
  }

    /* Map AIG into MIG using an exact database */
    mig_npn_resynthesis resyn{ true };
    exact_library<mig_network> exact_lib( resyn );

    /* perform graph mapping */
    map_params ps;
    ps.skip_delay_round = true;
    ps.required_time = std::numeric_limits<double>::max();
    mig_network mig = map( aig, exact_lib, ps );

    explorer_params exp_ps;
    explorer_stats exp_st;
    exp_ps.num_restarts = 120;
    exp_ps.random_seed = 3252;
    exp_ps.max_steps_no_impr = 50;
    exp_ps.timeout = 3000;
    exp_ps.compressing_scripts_per_step = 3;
    exp_ps.verbose = true;
    //ps.very_verbose = true;

    mig = deepsyn_aqfp( mig, exp_ps, &exp_st );
    // Carry out Refactoring: This process can identify and replace certain sub-networks with more optimized structures.
    // refactoring( fanout_mig, resyn );
    // fanout_mig = cleanup_dangling( fanout_mig );

    /* Create a miter network and check equivalence */
    aig_network miter_ntk = *miter<aig_network>( aig, mig );
    bool equivalent = *equivalence_checking( miter_ntk );
    assert( equivalent );

    /* Write out the optimized MIG */
    write_verilog( mig, out_filename);

    std::cout << "Mockturtle-based synthesis script has been run successfully!\n";
    std::cout << "Output file is: ";
    std::cout << out_filename;
    std::cout << "\n********** END **********\n\n";

}