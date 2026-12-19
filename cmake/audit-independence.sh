#!/usr/bin/env bash
# Audit a clean Ninja build and, if provided, the matching staged install.
set -euo pipefail
if [[ $# != 2 && $# != 3 ]]; then
  echo 'usage: bash audit-independence.sh BUILD NEW_EVIDENCE_DIR [INSTALL_PREFIX]' >&2
  exit 2
fi
unset CDPATH
build=$(cd -- "$1" && pwd -P)
out=$2
prefix=${3:-}
if [[ -n $prefix ]]; then prefix=$(cd -- "$prefix" && pwd -P); fi
mkdir -- "$out"
out=$(cd -- "$out" && pwd -P)
unset DYLD_LIBRARY_PATH DYLD_FALLBACK_LIBRARY_PATH DYLD_INSERT_LIBRARIES LD_LIBRARY_PATH LD_PRELOAD

fail() { echo "FAIL: $* ($out)" >&2; exit 1; }
clean() {
  local pattern=$1 rc=0
  shift
  LC_ALL=C grep -HinE "$pattern" "$@" || rc=$?
  [[ $rc == 1 ]] || fail "forbidden match or unreadable input: $pattern"
}
forbidden='cetlib|hep[-_]concurrency|sqlite|messagefacility|boost[/_:]+spirit|\bqi::|(^|[^[:alnum:]_])art(::|Config|_DIR|/)|libart[_\.-]|find_package\([[:space:]]*art([[:space:])]|$)|art_plugin_support|plugin_config_macros|AllowedConfigurationMacro|PluginSupport|FHICL_PROVIDE_ALLOWED_CONFIGURATION|fhicl-(sqlite|db|write-db)'
test_only='libtbb|(^|[ /])tbb/|TBB::|Catch2::|find_(dependency|package)\((TBB|Catch2)'
retired='(^|[^[:alnum:]_])_?allowed_configuration([^[:alnum:]_]|$)'
private='xxhash\.h|\bXXH[[:alnum:]_]*\b|FHiCLDriver|fhicl_parser\.tab\.h|location\.hh|oneapi::tbb|tbb::|[<"](oneapi/)?tbb/'

{ uname -a; printf 'build=%s\ninstall=%s\n' "$build" "$prefix"; } > "$out/inputs.log"
cache_value() { sed -n "s/^$1:[^=]*=//p" "$build/CMakeCache.txt"; }
source_dir=$(cache_value fhicl4_SOURCE_DIR)
package_build=$(cache_value fhicl4_BINARY_DIR)
[[ -d $source_dir/fhiclcpp4 && -d $package_build ]] || fail 'missing FHiCL source or build directory'
find "$source_dir/fhiclcpp4" "$source_dir/tools" "$source_dir/cmake" -type f \
  ! -name audit-independence.sh ! -name .DS_Store | LC_ALL=C sort > "$out/source-files.log"
{
  clean "$forbidden|$retired|FetchContent" "$source_dir/CMakeLists.txt" "$source_dir/fhiclcpp4Config.cmake.in"
  while IFS= read -r path; do clean "$forbidden|$retired" "$path"; done < "$out/source-files.log"
  grep -nEi 'BISON_TARGET|FLEX_TARGET|ADD_FLEX_BISON_DEPENDENCY|_OUTPUTS|parse_bison\.cc' "$source_dir/fhiclcpp4/CMakeLists.txt"
} > "$out/active-source-audit.log" 2>&1
find "$source_dir/doc" "$source_dir/adr" -type f ! -name '*.pdf' \
  -exec grep -IlE "$forbidden|Spirit|\bQi\b" {} + | LC_ALL=C sort > "$out/document-references.log"
test -s "$build/compile_commands.json" || fail 'configure with CMAKE_EXPORT_COMPILE_COMMANDS=ON'
ninja -C "$build" -t commands > "$out/ninja-commands.log"
ninja -C "$build" -t targets all > "$out/ninja-targets.log"
ninja -C "$build" -t deps > "$out/ninja-deps.log"
ctest --test-dir "$build" --show-only=json-v1 > "$out/ctest-inventory.json"
find "$build" -type f \( -name '*Config*.cmake' -o -name '*Targets*.cmake' -o -name '*Export*.cmake' \) \
  | LC_ALL=C sort > "$out/generated-files.log"
test -s "$out/generated-files.log" || fail 'no generated package metadata'
{
  clean "$forbidden" "$build/CMakeCache.txt" "$build/build.ninja" "$build/compile_commands.json" \
    "$out/ninja-commands.log" "$out/ninja-targets.log" "$out/ninja-deps.log"
  if [[ $(cache_value CMAKE_HOME_DIRECTORY) != "$source_dir" ]]; then
    top=$(cache_value CMAKE_HOME_DIRECTORY)/CMakeLists.txt
    clean "$forbidden|FetchContent" "$top"
    grep -Fx 'find_package(cetmodules 4 CONFIG REQUIRED)' "$top"
    [[ $(grep -E '^[[:space:]]*develop\(' "$top") == 'develop("fhicl4")' ]] || fail 'unexpected MPD develop set'
  fi
  while IFS= read -r path; do clean "$forbidden" "$path"; done < "$out/generated-files.log"
  grep -E '^(BUILD_TESTING|CMAKE_BUILD_TYPE|CMAKE_CXX_COMPILER|cetmodules_DIR|Boost_DIR|Catch2_DIR|TBB_DIR):' "$build/CMakeCache.txt"
  find "$build/CMakeFiles" -name CMakeCXXCompiler.cmake -exec grep -E 'CMAKE_CXX_COMPILER_(ID|VERSION) ' {} +
} > "$out/generated-audit.log" 2>&1 || fail 'generated metadata audit'
while IFS= read -r path; do
  if [[ $path == *Targets*.cmake ]]; then grep -nHE 'INTERFACE_|IMPORTED_|add_(library|executable)\(' "$path"; fi
done < "$out/generated-files.log" > "$out/target-properties.log"
test -s "$out/target-properties.log" || fail 'missing generated target properties'

if [[ -z $prefix ]]; then exit 0; fi
case $(uname -s) in
  Darwin) libs=(otool -L); trace=DYLD_PRINT_LIBRARIES=1 ;;
  Linux) libs=(ldd); trace=LD_DEBUG=libs ;;
  *) fail 'unsupported linker platform' ;;
esac
find -L "$prefix" -type f | LC_ALL=C sort > "$out/install-files.log"
while IFS= read -r path; do
  kind=$(file -b -- "$path")
  case $kind in
    *'ar archive'*) nm -g "$path" >> "$out/archive-symbols.log" ;;
    *Mach-O*|ELF*)
      "${libs[@]}" "$path" >> "$out/links.log"
      nm -g "$path" >> "$out/binary-symbols.log" ;;
    *) clean "$forbidden|$retired|$test_only" "$path" ;;
  esac
  if [[ $path == "$prefix/include/"* ]]; then
    clean "$private" "$path"
    case $path in */FHiCLDriver.h|*/fhicl_parser.tab.h|*/location.hh) fail "private header: $path" ;; esac
  fi
done < "$out/install-files.log"
clean "$forbidden|$retired" "$out/install-files.log"
clean "$forbidden|$test_only|not found" "$out/links.log"
clean "$forbidden|$retired|$test_only|\b_?sqlite3_|_ZN[KTV]*3tbb|_ZN[KTV]*6oneapi3tbb" \
  "$out/archive-symbols.log" "$out/binary-symbols.log"

for tool in fhicl-get fhicl-dump fhicl-expand; do
  env "$trace" "$prefix/bin/$tool" --help > "$out/$tool.trace" 2>&1
done
if [[ $(cache_value BUILD_TESTING) == ON ]]; then
  for test in parse_value_string_test tables_in_parallel_t ParameterSetRegistry_t ParameterSetRegistryCollision_t; do
    env "$trace" "$package_build/bin/$test" > "$out/$test.trace" 2>&1
  done
  for test in tables_in_parallel_t ParameterSetRegistry_t ParameterSetRegistryCollision_t; do
    grep -qi libtbb "$out/$test.trace" || fail "missing oneTBB test image: $test"
  done
else
  grep -Eq '"tests"[[:space:]]*:[[:space:]]*\[\]' "$out/ctest-inventory.json" || fail 'tests registered in tests-off build'
fi
if [[ $(uname -s) == Darwin ]]; then
  printf 'int main() {}\n' | c++ -x c++ - -o "$out/control"
  otool -L "$out/control" > "$out/control-links.log"
  env "$trace" "$out/control" > "$out/control.trace" 2>&1
  image_paths() { sed -nE 's/^dyld\[[0-9]+\]: <[^>]+> (\/.*)$/\1/p' "$@" | LC_ALL=C sort -u; }
  for log in "$out"/*.trace; do
    image_paths "$log" > "$log.images"
    test -s "$log.images" || fail "missing dyld images: $log"
  done
  image_paths "$out/control.trace" > "$out/control-images.log"
  image_paths "$out"/*.trace > "$out/loader-images.log"
  test -s "$out/control-images.log" && test -s "$out/loader-images.log" || fail 'missing dyld images'
  comm -13 "$out/control-images.log" "$out/loader-images.log" > "$out/non-control-images.log"
  while IFS= read -r image; do
    case $image in
      /usr/lib/*|/System/Library/*) ;;
      *) otool -L "$image" >> "$out/non-system-image-links.log" ;;
    esac
  done < "$out/non-control-images.log"
  clean "$forbidden" "$out/non-control-images.log" "$out/non-system-image-links.log"
  grep -iE "$forbidden" "$out/control-images.log" > "$out/incidental-system-images.log" || [[ $? == 1 ]]
  if grep -vE '^(/usr/lib/|/System/Library/)' "$out/incidental-system-images.log"; then
    fail 'forbidden non-system image in control'
  fi
else
  for log in "$out"/*.trace; do grep -q 'calling init:' "$log" || fail "missing Linux loader trace: $log"; done
  clean "$forbidden" "$out"/*.trace
fi
for tool in fhicl-get fhicl-dump fhicl-expand; do clean "$test_only" "$out/$tool.trace"; done
echo "Audit passed: $out"
