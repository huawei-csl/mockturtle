#include <mockturtle/mockturtle.hpp>
#include <mockturtle/networks/mig.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>
#include <lorina/aiger.hpp>

#include <lorina/diagnostics.hpp>


using namespace mockturtle;


// class diagnostics : public lorina::diagnostic_consumer
// {
// public:
//   void handle_diagnostic( lorina::diagnostic_level level, std::string const& message ) const override
//   {
//     std::cout << message;
//   }
// }; /* diagnostics */


int main( int argc, char* argv[] )
{
    if ( argc != 3 )
  {
    std::cout << "[e] Please give exactly two arguments, 1) which is the AIGER file to be optimized 2) output verilog netlist aboslute filepath\n";
    std::cout << "    For example: ./synthesis_mig test.aig out.v\n";
    return -1;
  }
  
  std::cout << "\n\n********** Starting Mokturtle-based MIG Synthesis Program **********\n";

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
    // mig_network mig = map( ntk, db );

    /* perform graph mapping */
    map_params ps;
    ps.skip_delay_round = true;
    ps.required_time = std::numeric_limits<double>::max();
    mig_network mig = map( aig, exact_lib, ps );

    /* Optimize and clean up the network */
    functional_reduction( mig );
    mig = cleanup_dangling( mig );
    
    resubstitution_params mig_ps;
    resubstitution_stats st;
    mig_ps.max_pis = 8u;
    mig_ps.max_inserts = 1u;
    mig_ps.progress = true;

    depth_view depth_mig{ mig };
    fanout_view fanout_mig{ depth_mig };

    uint32_t const size_before = fanout_mig.num_gates();
    mig_resubstitution( fanout_mig, mig_ps, &st );
    mig = cleanup_dangling( mig );
    // mig_resubstitution( mig );
    // mig = cleanup_dangling( mig );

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