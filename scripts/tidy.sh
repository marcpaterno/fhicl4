#!/bin/bash

set -euo pipefail

usage() {
    printf '%s\n' \
        'Usage: bash scripts/tidy.sh (--project NAME | --build-dir DIR) [--clang-tidy-dir DIR] [--base REF] [--diff-only] [--jobs N] [--all-tus | -- FILE...]' \
        'Run run-clang-tidy in parallel on touched C++ translation units and fail closed on diagnostics.' \
        'Omit FILE arguments to check C++ sources modified since --base (default: upstream/main, origin/main, main, upstream/develop, origin/develop, develop, or HEAD).'
}

project=""
build_dir=""
clang_tidy_dir="${CLANG_TIDY_DIR:-}"
base_ref=""
diff_only=0
all_tus=0
jobs=""
explicit_files=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --project|--build-dir|--clang-tidy-dir|--base|--jobs|-j)
            if [[ $# -lt 2 || -z "$2" || "$2" == --* ]]; then
                printf 'Missing value for %s\n' "$1" >&2
                exit 2
            fi
            case "$1" in
                --project) project="$2" ;;
                --build-dir) build_dir="$2" ;;
                --clang-tidy-dir) clang_tidy_dir="$2" ;;
                --base) base_ref="$2" ;;
                --jobs|-j) jobs="$2" ;;
            esac
            shift 2
            ;;
        --diff-only)
            diff_only=1
            shift
            ;;
        --all-tus)
            all_tus=1
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        --)
            shift
            while [[ $# -gt 0 ]]; do
                explicit_files+=("$1")
                shift
            done
            ;;
        -*)
            printf 'Unknown argument: %s\n' "$1" >&2
            usage >&2
            exit 2
            ;;
        *)
            explicit_files+=("$1")
            shift
            ;;
    esac
done

if [[ -z "$project" && -z "$build_dir" || -n "$project" && -n "$build_dir" ]]; then
    usage >&2
    exit 2
fi

if [[ "$all_tus" == 1 && "${#explicit_files[@]}" -gt 0 ]]; then
    printf 'Cannot combine --all-tus with explicit FILE arguments\n' >&2
    exit 2
fi

if [[ -n "$jobs" && ! "$jobs" =~ ^[1-9][0-9]*$ ]]; then
    printf 'Invalid value for --jobs: %s\n' "$jobs" >&2
    exit 2
fi

# Preserve logical paths (such as srcs/fhicl4 symlinks in MPD workspaces) so
# file patterns match compile_commands.json entries.
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source_dir="$(cd "$script_dir/.." && pwd)"

clang_tidy_bin_args=()
if [[ -n "$clang_tidy_dir" ]]; then
    if [[ ! -d "$clang_tidy_dir" ]]; then
        printf 'Clang-tidy directory does not exist: %s\n' "$clang_tidy_dir" >&2
        exit 1
    fi
    clang_tidy_dir="$(cd "$clang_tidy_dir" && pwd)"
    PATH="$clang_tidy_dir:$PATH"
    export PATH
    if [[ -x "$clang_tidy_dir/clang-tidy" ]]; then
        clang_tidy_bin_args+=(-clang-tidy-binary "$clang_tidy_dir/clang-tidy")
    fi
fi

if [[ -n "$project" ]]; then
    build_dir="$(spack mpd info --build "$project")"
    if [[ ! -d "$build_dir" ]]; then
        printf 'MPD build directory does not exist: %s\n' "$build_dir" >&2
        exit 1
    fi
    spack mpd select --project "$project"
    if ! command -v run-clang-tidy >/dev/null 2>&1; then
        top_dir="$(spack mpd info --top "$project")"
        if [[ -d "$top_dir/local/.spack-env/view/bin" ]]; then
            PATH="$top_dir/local/.spack-env/view/bin:$PATH"
            export PATH
        fi
    fi
else
    if [[ ! -d "$build_dir" ]]; then
        printf 'Build directory does not exist: %s\n' "$build_dir" >&2
        exit 1
    fi
    build_dir="$(cd "$build_dir" && pwd)"
fi

if [[ ! -f "$build_dir/compile_commands.json" ]]; then
    printf 'Compilation database not found: %s/compile_commands.json\n' "$build_dir" >&2
    exit 1
fi

if ! command -v run-clang-tidy >/dev/null 2>&1; then
    printf 'run-clang-tidy not found in PATH (pass --clang-tidy-dir DIR or set CLANG_TIDY_DIR)\n' >&2
    exit 1
fi

if ! command -v python3 >/dev/null 2>&1; then
    printf 'python3 not found in PATH\n' >&2
    exit 1
fi

resolve_diff_base() {
    local ref="$base_ref"
    if [[ -z "$ref" ]]; then
        local candidate
        for candidate in upstream/main origin/main main upstream/develop origin/develop develop HEAD; do
            if git -C "$source_dir" rev-parse --verify --quiet "${candidate}^{commit}" >/dev/null; then
                ref="$candidate"
                break
            fi
        done
    fi
    if [[ -z "$ref" ]]; then
        printf 'Unable to determine git base reference in %s\n' "$source_dir" >&2
        exit 1
    fi
    if ! git -C "$source_dir" rev-parse --verify --quiet "${ref}^{commit}" >/dev/null; then
        printf 'Git base reference not found: %s\n' "$ref" >&2
        exit 1
    fi
    git -C "$source_dir" merge-base "$ref" HEAD
}

escape_regex_paths() {
    python3 -c 'import re, sys
mode = sys.argv[1]
for p in sys.argv[2:]:
    if mode == "exact":
        print("^" + re.escape(p) + "$")
    else:
        print("^" + re.escape(p))' "$@"
}

diff_base=""
if [[ "$diff_only" == 1 || ( "$all_tus" == 0 && "${#explicit_files[@]}" -eq 0 ) ]]; then
    diff_base="$(resolve_diff_base)"
fi

target_patterns=()

if [[ "$all_tus" == 1 ]]; then
    dir_paths=()
    for subdir in fhiclcpp4 tools; do
        if [[ -d "$source_dir/$subdir" ]]; then
            dir_paths+=("$source_dir/$subdir/")
        fi
    done
    if [[ "${#dir_paths[@]}" -gt 0 ]]; then
        while IFS= read -r pattern; do
            target_patterns+=("$pattern")
        done < <(escape_regex_paths prefix "${dir_paths[@]}")
    fi
elif [[ "${#explicit_files[@]}" -gt 0 ]]; then
    resolved_files=()
    for file in "${explicit_files[@]}"; do
        candidate="$file"
        if [[ ! -f "$candidate" && -f "$source_dir/$file" ]]; then
            candidate="$source_dir/$file"
        fi
        if [[ ! -f "$candidate" ]]; then
            printf 'File not found: %s\n' "$file" >&2
            exit 1
        fi
        abs_file="$(cd "$(dirname "$candidate")" && printf '%s/%s' "$(pwd)" "$(basename "$candidate")")"
        resolved_files+=("$abs_file")
    done
    while IFS= read -r pattern; do
        target_patterns+=("$pattern")
    done < <(escape_regex_paths exact "${resolved_files[@]}")
else
    touched_sources=()
    while IFS= read -r rel; do
        [[ -z "$rel" ]] && continue
        abs_file="$source_dir/$rel"
        [[ -f "$abs_file" ]] || continue
        duplicate=0
        if [[ "${#touched_sources[@]}" -gt 0 ]]; then
            for existing in "${touched_sources[@]}"; do
                if [[ "$existing" == "$abs_file" ]]; then
                    duplicate=1
                    break
                fi
            done
        fi
        if [[ "$duplicate" == 0 ]]; then
            touched_sources+=("$abs_file")
        fi
    done < <(
        git -C "$source_dir" diff --name-only --diff-filter=ACMR "$diff_base" -- \
            '*.cpp' '*.c' '*.cxx' '*.cc'
        git -C "$source_dir" ls-files --others --exclude-standard -- \
            '*.cpp' '*.c' '*.cxx' '*.cc'
    )

    touched_headers="$(
        git -C "$source_dir" diff --name-only --diff-filter=ACMR "$diff_base" -- \
            '*.hpp' '*.h' '*.hxx' '*.icc'
        git -C "$source_dir" ls-files --others --exclude-standard -- \
            '*.hpp' '*.h' '*.hxx' '*.icc'
    )"
    if [[ -n "$touched_headers" ]]; then
        printf 'Note: modified header(s) detected; pass --all-tus to check all translation units.\n' >&2
    fi

    if [[ "${#touched_sources[@]}" -eq 0 ]]; then
        printf 'No modified C++ translation units to analyze.\n'
        exit 0
    fi

    while IFS= read -r pattern; do
        target_patterns+=("$pattern")
    done < <(escape_regex_paths exact "${touched_sources[@]}")
fi

if [[ "${#target_patterns[@]}" -eq 0 ]]; then
    printf 'No C++ translation units selected.\n'
    exit 0
fi

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT
log_file="$tmp_dir/clang-tidy.log"
diff_file="$tmp_dir/patch.diff"

tidy_cmd=(run-clang-tidy -p "$build_dir")
if [[ "${#clang_tidy_bin_args[@]}" -gt 0 ]]; then
    tidy_cmd+=("${clang_tidy_bin_args[@]}")
fi
if [[ -n "$jobs" ]]; then
    tidy_cmd+=(-j "$jobs")
fi
tidy_cmd+=("${target_patterns[@]}")

set +e
(cd "$source_dir" && "${tidy_cmd[@]}") >"$log_file" 2>&1
tidy_exit=$?
set -e

if [[ "$tidy_exit" -ne 0 ]] || grep -q "No checks enabled\.\|Invalid .* regular expression:\|Traceback\|RuntimeError\|ModuleNotFoundError\|ImportError" "$log_file"; then
    cat "$log_file" >&2
    if [[ "$tidy_exit" -ne 0 ]]; then
        exit "$tidy_exit"
    fi
    exit 1
fi

filter_args=()
if [[ "$diff_only" == 1 ]]; then
    git -C "$source_dir" diff --unified=0 "$diff_base" -- \
        '*.cpp' '*.hpp' '*.c' '*.h' '*.cxx' '*.cc' '*.hxx' '*.icc' > "$diff_file"
else
    : > "$diff_file"
    filter_args+=(--all)
fi

python3 "$script_dir/clang_tidy_diff_issues.py" \
    --log "$log_file" \
    --diff "$diff_file" \
    --source-dir "$source_dir" \
    ${filter_args[@]+"${filter_args[@]}"}
