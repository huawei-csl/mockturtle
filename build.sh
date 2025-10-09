#!/bin/bash
mkdir build

# Build ABC static library
pushd ext/abc
make -j ABC_USE_NAMESPACE=abc ABC_USE_NO_READLINE=1 ABC_USE_NO_CUDD=1 libabc.a
popd

mkdir lib/abc_static
cp ext/abc/libabc.a lib/abc_static/.

# Build required mockturtle executables
pushd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_ABC=ON ..
make -j mig_synthesis_explorer_single
# make -j mig_synthesis_explorer
# make -j mig_synthesis
