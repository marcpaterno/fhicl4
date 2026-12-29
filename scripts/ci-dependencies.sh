#!/usr/bin/env bash
# Install non-distribution dependencies in a private prefix (Git >= 2.49).
set -euo pipefail
unset CDPATH
if [[ $# != 2 || ( $1 != core && $1 != mp-units ) ]]; then
  echo 'usage: bash scripts/ci-dependencies.sh {core|mp-units} NEW_DIRECTORY' >&2
  exit 2
fi
mkdir -- "$2"
cd "$2"
prefix=$PWD/install

# cetmodules 4.02.01
git clone --depth 1 --revision=16172ac145bf20461760df1cb6f45ebbceb0b0b7 \
  https://github.com/FNALssi/cetmodules.git cetmodules
cmake -G Ninja -S cetmodules -B cet-build -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DBUILD_TESTING=OFF -DBUILD_DOCS=OFF
cmake --build cet-build --target install --parallel "${JOBS:-4}"

if [[ $1 == mp-units ]]; then
  # mp-units v2.5.0; match the consumer contract in cmake/mp-units-validate.cmake.
  git clone --depth 1 --revision=27d2def9082ce00d7eb4f75695dbead4a748f23f \
    https://github.com/mpusz/mp-units.git mp-units
  cmake -G Ninja -S mp-units/src -B units-build -DCMAKE_INSTALL_PREFIX="$prefix" \
    -DCMAKE_CXX_STANDARD=23 -DCMAKE_CXX_STANDARD_REQUIRED=ON -DCMAKE_CXX_EXTENSIONS=OFF \
    -DMP_UNITS_BUILD_INSTALL=ON -DMP_UNITS_BUILD_CXX_MODULES=OFF \
    -DMP_UNITS_API_STD_FORMAT=ON -DMP_UNITS_API_CONTRACTS=NONE -DMP_UNITS_API_NO_CRTP=OFF
  cmake --build units-build --target install --parallel "${JOBS:-4}"
fi
