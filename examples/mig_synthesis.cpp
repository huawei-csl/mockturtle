#include <mockturtle/mockturtle.hpp>
#include <mockturtle/networks/mig.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>
#include <lorina/aiger.hpp>
#include <mockturtle/algorithms/node_resynthesis/sop_factoring.hpp>

#include <lorina/diagnostics.hpp>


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

    std::cout << "AIG network has been mapped as MIG network." << std::endl;

    // explorer

    int num_iterations = 3;
    for (int i = 0; i < num_iterations ; ++i) {

      std::cout << "Running synthesis iteration " << i << std::endl;
      // Perform Structural Hashing: This simplifies the MIG by merging structurally equivalent nodes.
      // mockturtle::structural_hashing(mig);

      // Optimize with Functional Reduction: Use the functional reduction to simplify the logic by removing redundant gates.
      functional_reduction_params fun_redu_ps;
      fun_redu_ps.max_iterations = 0;
      fun_redu_ps.num_patterns = 512;
      fun_redu_ps.progress = false;
      functional_reduction( mig, fun_redu_ps );
      mig = cleanup_dangling( mig );
      
      // MIG Balancing: This balances the MIG to optimize the depth, which is crucial for delay optimization.
      // lut_map_params balancing_ps;
      // ps.cut_enumeration_ps.cut_size = 4u;
      // lut_map_stats balancing_st;
      // mig = esop_balancing( mig, balancing_ps, &balancing_st );

      // Apply Resubstitution: Resubstitution attempts to replace parts of the network with simpler sub-networks, reducing gate count.
      resubstitution_params resub_ps;
      resubstitution_stats resub_st;
      resub_ps.max_pis = 8u;
      resub_ps.max_inserts = 2u;
      resub_ps.progress = false;
      
      depth_view depth_mig{ mig };
      fanout_view fanout_mig{ depth_mig };

      mig_resubstitution( fanout_mig, resub_ps, &resub_st );
      fanout_mig = cleanup_dangling( fanout_mig );
      mig = fanout_mig;

      //Carry out Refactoring: This process can identify and replace certain sub-networks with more optimized structures.
      // sop_factoring<mig_network> mig_resyn;
      // refactoring_params refactor_ps;
      // refactoring_stats refactor_st;
      // refactoring( mig, mig_resyn );
      // mig = cleanup_dangling( mig );
      // mig = fanout_mig;

      std::cout << "Number of nodes: " << mig.num_gates() << " | Estimated gain: " << resub_st.estimated_gain << std::endl;
    }

    // Carry out Refactoring: This process can identify and replace certain sub-networks with more optimized structures.
    // refactoring( fanout_mig, resyn );
    // fanout_mig = cleanup_dangling( fanout_mig );

    /* Create a miter network and check equivalence */
    aig_network miter_ntk = *miter<aig_network>( aig, mig );
    bool equivalent = *equivalence_checking( miter_ntk );

    /* Write out the optimized MIG */
    write_verilog( mig, out_filename);

    std::cout << "Mockturtle-based synthesis script has been run successfully!\n";
    std::cout << "Output file is: ";
    std::cout << out_filename;
    std::cout << "\n********** END **********\n\n";

}