#!/bin/bash

# Reassemble the data-file list split by cetmodules 4.02.00/4.02.01, then leave
# cleanup, required-file checks and execution to its original wrapper.
wrapper=$1
shift
args=()
while (($#)); do
  case $1 in
    --datafiles=*)
      datafiles=${1#*=}
      shift
      while (($#)) && [[ $1 != --dirty-workdir && $1 != --skip-return-code=* ]]; do
        datafiles+=";$1"
        shift
      done
      if (($# == 0)); then
        printf '%s\n' 'cet_test wrapper: missing --skip-return-code' >&2
        exit 1
      fi
      args+=("--datafiles=$datafiles")
      ;;
    --skip-return-code=*)
      args+=("$1")
      shift
      exec "$wrapper" "${args[@]}" "$@"
      ;;
    *)
      args+=("$1")
      shift
      ;;
  esac
done
printf '%s\n' 'cet_test wrapper: missing --skip-return-code' >&2
exit 1
