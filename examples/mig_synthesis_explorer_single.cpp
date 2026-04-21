#include <mockturtle/mockturtle.hpp>
#include <mockturtle/networks/mig.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>
#include <lorina/aiger.hpp>
#include <mockturtle/algorithms/node_resynthesis/sop_factoring.hpp>
#include <mockturtle/algorithms/mapper.hpp>
#include <mockturtle/algorithms/node_resynthesis/xag_npn.hpp>

#include <lorina/diagnostics.hpp>

#include <mockturtle/algorithms/explorer.hpp>

#include <cstdlib> // for atoi
//#include <cstdint> // for uint32_t

using namespace mockturtle;


void export_mig( mockturtle::mig_network const& mig )
{
  std::cout << "===MIG_BEGIN===\n";

  mig.foreach_node( [&]( auto n )
  {
    auto id = mig.node_to_index( n );

    if ( mig.is_constant( n ) )
    {
      std::cout << "NODE " << id << " CONST\n";
    }
    else if ( mig.is_pi( n ) )
    {
      std::cout << "NODE " << id << " PI\n";
    }
    else
    {
      std::cout << "NODE " << id << " MAJ";

      mig.foreach_fanin( n, [&]( auto const& f )
      {
        auto child = mig.get_node( f );
        auto child_id = mig.node_to_index( child );
        bool inv = mig.is_complemented( f );

        std::cout << " " << child_id << ":" << inv;
      });

      std::cout << "\n";
    }
  });

  std::cout << "===MIG_OUTPUTS===\n";
  mig.foreach_po( [&]( auto const& f )
  {
    auto node = mig.get_node( f );
    auto id = mig.node_to_index( node );
    bool inv = mig.is_complemented( f );

    std::cout << "OUTPUT " << id << ":" << inv << "\n";
  });

  std::cout << "===MIG_END===\n";
}



int main( int argc, char* argv[] )
{
  if ( (argc != 4) && (argc != 8) && (argc != 9) )
  {
    std::cout << "[e] Please give exactly three arguments:" << std::endl;
    std::cout << "    1) which is the AIGER file to be optimized" << std::endl;
    std::cout << "    2) output verilog netlist aboslute filepath" << std::endl;
    std::cout << "    3) random seed to be used for the run" << std::endl;
    std::cout << "    For example: ./synthesis_mig test.aig out.v 3252" << std::endl;
    // second option
    std::cout << "    1) which is the AIGER file to be optimized" << std::endl;
    std::cout << "    2) output verilog netlist aboslute filepath" << std::endl;
    std::cout << "    3) random seed to be used for the run" << std::endl;
    std::cout << "    4) script_id" << std::endl;
    std::cout << "    5) max_steps" << std::endl;
    std::cout << "    6) compressing scripts per step" << std::endl;
    std::cout << "    7) compress_decompress_flag (0x1: suppress compression, 0x2: suppress decompression)" << std::endl;
    std::cout << "    For example: ./synthesis_mig test.aig out.v 3252 1 15 3 0" << std::endl;

    return -1;
  }

  uint32_t script_id = -1;
  uint32_t compressing_scripts_per_step = 3;
  uint32_t compress_decompress_flag = 0x0;
  uint32_t max_steps = 100000u;

  if ( argc == 8 || argc == 9 )
  {
    script_id = std::stoi( argv[4] );
    max_steps = std::stoul(argv[5]);
    compressing_scripts_per_step = std::stoul(argv[6]);
    compress_decompress_flag = std::stoul(argv[7]);
  }

  std::cout << "\n\n********** Starting Mokturtle-based MIG Synthesis **********\n";

  std::string in_filename( argv[1] );
  std::string out_filename( argv[2] );
  std::string out_filename_aig;

  u_int32_t input_random_seed = std::stoul(argv[3]); // or atoi(argv[3])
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

    // cleanup after loading from files
    rewrite_params rps;
    rewrite( mig, exact_lib, rps );
    mig = cleanup_dangling( mig );

    explorer_params exp_ps;
    explorer_stats exp_st;
    exp_ps.num_restarts = 1;
    exp_ps.random_seed = input_random_seed;
    exp_ps.max_steps_no_impr = 50;
    exp_ps.timeout = 300;
    exp_ps.compressing_scripts_per_step = compressing_scripts_per_step;
    exp_ps.verbose = true;
    exp_ps.script_id = script_id;
    exp_ps.compress_decompress_flag = compress_decompress_flag;
    exp_ps.max_steps = max_steps;
    //ps.very_verbose = true;

    if (argc != 9) // do one pass
    {
      mig = deepsyn_aqfp( mig, exp_ps, &exp_st );
      export_mig( mig );
      depth_view d( mig );

      
      /* Create a miter network and check equivalence */
      aig_network miter_ntk = *miter<aig_network>( aig, mig );
      bool equivalent = *equivalence_checking( miter_ntk );
      assert( equivalent );

      // Perform final optimizations?
      // aqfp_assumptions_legacy aqfp_ps;
      // aqfp_ps.splitter_capacity = 4;
      // aqfp_ps.branch_pis = true;
      // aqfp_ps.balance_pis = true;
      // aqfp_ps.balance_pos = true;

      // buffer_insertion_params bps;
      // bps.assume = legacy_to_realistic( aqfp_ps );
      // bps.scheduling = buffer_insertion_params::better_depth;
      // bps.optimization_effort = buffer_insertion_params::until_sat;
      // buffer_insertion buf_inst( mig, bps );

      // buffered_mig_network buffered_mig;
      // auto num_buffers = buf_inst.run( buffered_mig );
      // auto JJ_depth = buf_inst.depth();
      // auto JJ_count = mig.num_gates() * 6 + num_buffers * 2;
      // auto JJ_EDP = JJ_depth * JJ_count;
      // bool bv = verify_aqfp_buffer( buffered_mig, bps.assume, buf_inst.pi_levels() );

      // std::cout << "num_buffers : " << num_buffers << std::endl;
      // std::cout << "JJ_depth    : " << JJ_depth << std::endl;
      // std::cout << "JJ_count    : " << JJ_count << std::endl;
      // std::cout << "JJ_EDP      : " << JJ_EDP << std::endl;
      // std::cout << "bv          : " << bv << std::endl;
      // bool cec = abc_cec_impl( buffered_mig, benchmark_aqfp_path( benchmark ) );
      // Carry out Refactoring: This process can identify and replace certain sub-networks with more optimized structures.
      // refactoring( fanout_mig, resyn );
      // fanout_mig = cleanup_dangling( fanout_mig );

      auto gates = mig.num_gates();
      auto depth = d.depth();

      // print gates and depth
      std::cout << "Gates: " << gates << "\n";
      std::cout << "Depth: " << depth << "\n";

      /* Write out the optimized MIG */
      write_verilog( mig, out_filename);


      // replace *.v with *.aig in out_filename
      out_filename_aig = out_filename.substr( 0, out_filename.size() - 2 );
      out_filename_aig += ".aig";

      // Original baseline AIG (unchanged)
      aig_network aig_out = cleanup_dangling<mig_network, aig_network>( mig );
      write_aiger( aig_out, out_filename_aig );

      // XAG resynthesis library (correct replacement)
      xag_npn_resynthesis<xag_network> xag_resyn;
      exact_library<xag_network> xag_lib( xag_resyn );

      // --- New: cut-based mapping variants (via XAG) ---
      for (int k : {5, 6, 7})
      {
        map_params ps_map;
        map_stats st_map;
        ps_map.cut_enumeration_ps.cut_size = k;

        // MIG ? XAG
        xag_network xag = map( mig, xag_lib, ps_map, &st_map );
        xag = cleanup_dangling( xag );

        // XAG ? AIG
        aig_network aig_mapped = cleanup_dangling<xag_network, aig_network>( xag );

        std::string out_filename_aig_k = out_filename.substr( 0, out_filename.size() - 2 );
        out_filename_aig_k += "_cut_" + std::to_string(k) + ".aig";

        write_aiger( aig_mapped, out_filename_aig_k );
      }

      // continue running the script

      std::cout << "Mockturtle-based synthesis script has been run successfully!\n";
      std::cout << "Output files are: ";
      std::cout << out_filename << " and " << out_filename_aig;
      std::cout << "\n********** END **********\n\n";
    }

    else if (argc == 9) // do passes as user requests
    {
      // until user select 'n'
      while(true) {
        // ask the user if they want to continue running the script
        std::string user_input;
        std::cout << "Do you want to continue running the script? (y/n):" << std::endl;
        std::cin >> user_input;
        if (user_input == "y")
        {
          std::string seed;
          // including newline
          std::cout << "Please enter the random seed to be used for the run:" << std::endl;
          std::cin >> seed;

          // decompress compress  flag
          std::string compress_decompress_flag;
          std::cout << "Please enter the compress_decompress_flag (0x1: suppress compression, 0x2: suppress decompression):" << std::endl;
          ;
          std::cin >> compress_decompress_flag;

          // script_id
          std::string script_id;
          std::cout << "Please enter the script_id:" << std::endl;
          
          std::cin >> script_id;

          // out filename
          std::string out_filename;
          std::cout << "Please enter the output verilog netlist aboslute filepath:" << std::endl;
          std::cin >> out_filename;

          exp_ps.random_seed = std::stoul(seed);
          exp_ps.script_id = std::stoul(script_id);
          exp_ps.compress_decompress_flag = std::stoul(compress_decompress_flag);

          mig = deepsyn_aqfp( mig, exp_ps, &exp_st );
          export_mig( mig );
          depth_view d( mig );

          auto gates = mig.num_gates();
          auto depth = d.depth();

          // print gates and depth
          std::cout << "Gates: " << gates << "\n";
          std::cout << "Depth: " << depth << "\n";

          /* Write out the optimized MIG */
          write_verilog( mig, out_filename );

          // replace *.v with *.aig in out_filename
          out_filename_aig = out_filename.substr( 0, out_filename.size() - 2 );
          out_filename_aig += ".aig";

          aig_network aig_out = cleanup_dangling<mig_network, aig_network>( mig );
          write_aiger( aig_out, out_filename_aig );

          // XAG resynthesis library (correct replacement)
          xag_npn_resynthesis<xag_network> xag_resyn;
          exact_library<xag_network> xag_lib( xag_resyn );

          // --- New: cut-based mapping variants (via XAG) ---
          for (int k : {5, 6, 7})
          {
            map_params ps_map;
            map_stats st_map;
            ps_map.cut_enumeration_ps.cut_size = k;

            // MIG ? XAG
            xag_network xag = map( mig, xag_lib, ps_map, &st_map );
            xag = cleanup_dangling( xag );

            // XAG ? AIG
            aig_network aig_mapped = cleanup_dangling<xag_network, aig_network>( xag );

            std::string out_filename_aig_k = out_filename.substr( 0, out_filename.size() - 2 );
            out_filename_aig_k += "_cut_" + std::to_string(k) + ".aig";

            write_aiger( aig_mapped, out_filename_aig_k );
          }

          std::cout << "Mockturtle-based synthesis script has been run successfully!\n";
          std::cout << "Output files are: ";
          std::cout << out_filename << " and " << out_filename_aig;
          std::cout << "\n********** END **********\n\n";
      }
      else
      {
        break;
      }
    }
   
     
      //
      return 0;
    }

}

