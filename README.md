[![Actions Status](https://github.com/lsils/mockturtle/workflows/Linux%20CI/badge.svg)](https://github.com/lsils/mockturtle/actions)
[![Actions Status](https://github.com/lsils/mockturtle/workflows/MacOS%20CI/badge.svg)](https://github.com/lsils/mockturtle/actions)
[![Actions Status](https://github.com/lsils/mockturtle/workflows/Windows%20CI/badge.svg)](https://github.com/lsils/mockturtle/actions)
[![Coverage Status](https://codecov.io/gh/lsils/mockturtle/branch/master/graph/badge.svg?token=KSC1MP2VCM)](https://codecov.io/gh/lsils/mockturtle)
[![Documentation Status](https://readthedocs.org/projects/mockturtle/badge/?version=latest)](http://mockturtle.readthedocs.io/en/latest/?badge=latest)
[![License: BSD-3-Clause-Clear](https://img.shields.io/badge/License-BSD--3--Clause--Clear-blue.svg)](LICENSE.md)

# mockturtle

<img src="https://cdn.jsdelivr.net/gh/lsils/mockturtle@master/mockturtle.svg" width="64" height="64" align="left" style="margin-right: 12pt" />
mockturtle is a C++-17 logic network library.  It provides several logic
network implementations (such as And-inverter graphs, Majority-inverter graphs,
and k-LUT networks), and generic algorithms for logic synthesis and logic
optimization.

[Read the full documentation.](http://mockturtle.readthedocs.io/en/latest/?badge=latest)

## About This Fork

This repository is a fork of the original mockturtle project: https://github.com/lsils/mockturtle

This fork may diverge from upstream in functionality and packaging.
Notably, at the time this fork was created, an interactive CLI for
mockturtle was not available upstream, so we implemented our own here.
For general concepts and algorithms, the upstream documentation remains a
useful reference, but fork-specific behavior is documented in this
repository.

## Example

The following code snippet reads an AIG from an Aiger file, enumerates all cuts
and prints them for each node.

```c++
#include <mockturtle/mockturtle.hpp>
#include <lorina/aiger.hpp>

mockturtle::aig_network aig;
auto const result = lorina::read_aiger( "file.aig", mockturtle::aiger_reader( aig ) );
assert( result == lorina::return_code::success );

auto const cuts = cut_enumeration( aig );
aig.foreach_node( [&]( auto node ) {
  std::cout << cuts.cuts( aig.node_to_index( node ) ) << "\n";
} );
```

## Installation requirements

A modern compiler is required to build *mockturtle*.  We are continuously
testing with Clang 12.0.1, GCC 9.3.0, and GCC 10.2.0.  More information can be
found in the [documentation](http://mockturtle.readthedocs.io/en/latest/getting_started.html).

## EPFL logic synthesis libraries

mockturtle is part of the [EPFL logic synthesis](https://lsi.epfl.ch/page-138455-en.html) libraries.  The other libraries and several examples on how to use and integrate the libraries can be found in the [logic synthesis tool showcase](https://github.com/lsils/lstools-showcase).

## Installing mockturtle
```
chmod +x build.sh
./build.sh
```

## License

- This fork is released under the BSD-3-Clause-Clear license. See `ext/oss_eda_base/ext/oss_eda_flow_scripts/synth/mockturtle/LICENSE.md`.
- The original mockturtle project is MIT-licensed. For reference, see `ext/oss_eda_base/ext/oss_eda_flow_scripts/synth/mockturtle/original_license.md` and the upstream repository.
- This repository includes third-party components that may have their own licenses (for example, under `ext/` and `lib/`). Please refer to the respective directories/files for their license terms.
