#!/usr/bin/env bash
# Standalone verification with dependencies supplied by the caller.
set -euo pipefail
unset CDPATH LD_LIBRARY_PATH DYLD_LIBRARY_PATH DYLD_FALLBACK_LIBRARY_PATH
if [[ $# != 2 || ( $1 != core && $1 != mp-units ) ]]; then
  echo 'usage: bash scripts/verify.sh {core|mp-units} NEW_DIRECTORY' >&2
  exit 2
fi
src=$(cd "$(dirname "$0")/.." && pwd -P)
mkdir -- "$2"
out=$(cd "$2" && pwd -P)
echo "Verification directory: $out"
jobs=${JOBS:-4}
units=OFF
if [[ $1 == mp-units ]]; then units=ON; fi

cmake -S "$src" -B "$out/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$out/install" -DCMAKE_CXX_SCAN_FOR_MODULES=OFF -DBUILD_TESTING=ON \
  -DFHICL4_ENABLE_MP_UNITS="$units" -DFHICL4_MP_UNITS_STD_FORMAT=ON
cmake --build "$out/build" --parallel "$jobs"
ctest --test-dir "$out/build" -j "$jobs" --no-tests=error --output-on-failure \
  --output-junit "$out/tests.xml"
# CTest can exit successfully even when tests were skipped or disabled.
python3 - "$out/tests.xml" <<'PY'
import sys
import xml.etree.ElementTree as ET

suite = ET.parse(sys.argv[1]).getroot()
cases = suite.findall('testcase')
passed = sum(case.get('status') == 'run' and not case.findall('failure')
             and not case.findall('error') and not case.findall('skipped') for case in cases)
total = int(suite.attrib['tests'])
if not total or total != len(cases) or passed != total:
    sys.exit(f'JUnit total/listed/passed: {total}/{len(cases)}/{passed}')
print(f'Passed {passed}/{total}')
PY

cmake --install "$out/build" --verbose > "$out/install.log"
bash "$src/cmake/audit-independence.sh" "$out/build" "$out/audit" "$out/install"

consumer() {
  local build=$out/consumer-$1
  cmake -S "$src/scripts/consumer" -B "$build" -G Ninja \
    -DFHICL4_PREFIX="$out/install" -DWITH_UNITS="$1"
  cmake --build "$build" --parallel "$jobs"
  "$build/consumer" > "$build/run.log"
  echo "Installed consumer passed (WITH_UNITS=$1)"
}
consumer OFF
if [[ $units == ON ]]; then consumer ON; fi
