#!/bin/bash

TEST_PGM=$1
TEST_ARGS="--lookup-policy=nonabsolute"
WORKDIR=`mktemp -d ${TMPDIR:-/tmp}/$(basename $TEST_PGM).XXXXXXXXXX`
[[ -n "$WORKDIR" ]] && [[ -d "$WORKDIR" ]] || [[ -w "$WORKDIR" ]] || exit 1

# Clean up if we're not debugging.
[[ -z "$DEBUG" ]] && trap "[[ -d \"$WORKDIR\" ]] && rm -rf \"$WORKDIR\"" EXIT

OUTPUT_FILE=${WORKDIR}/out.txt

export FHICL_FILE_PATH="$WORKDIR"

rm -rf ${OUTPUT_FILE}
${TEST_PGM} ${TEST_ARGS} > ${OUTPUT_FILE} <<EOF
EOF
STATUS=$?
[[ ${STATUS} == 0 ]] || exit 10
[[ -r ${OUTPUT_FILE}   ]] || exit 11
[[ ! -s ${OUTPUT_FILE} ]] || exit 12

rm -rf ${OUTPUT_FILE}
${TEST_PGM} ${TEST_ARGS} - > ${OUTPUT_FILE} <<EOF
hello
EOF
STATUS=$?
[[ ${STATUS} == 0 ]] || exit 20
[[ -r ${OUTPUT_FILE} ]] || exit 21
[[ -s ${OUTPUT_FILE} ]] || exit 22

rm -rf ${OUTPUT_FILE}
${TEST_PGM} ${TEST_ARGS} a b c > ${OUTPUT_FILE}
STATUS=$?
[[ ${STATUS} == 3 ]] || exit 30

${TEST_PGM} --lookup-policy=unknown > ${OUTPUT_FILE} 2>&1
STATUS=$?
[[ ${STATUS} == 1 ]] || exit 41
[[ -s ${OUTPUT_FILE} ]] || exit 42

${TEST_PGM} --unknown-option > ${OUTPUT_FILE} 2>&1
STATUS=$?
[[ ${STATUS} == 1 ]] || exit 43
[[ -s ${OUTPUT_FILE} ]] || exit 44

rm -rf ${OUTPUT_FILE}
F1=${WORKDIR}/F1.txt
F2=${WORKDIR}/F2.txt
F3=${WORKDIR}/F3.txt
FEXPECTED=${WORKDIR}/expected.txt
cat - > ${F1} <<EOF
hello
EOF
cat - > ${F2} <<EOF
#include "${F1}"
there
EOF
cat - > ${F3} <<EOF
#include "${F2}"
moo
oink
EOF
cat - > ${FEXPECTED} <<EOF
hello
there
moo
oink
EOF
${TEST_PGM} ${TEST_ARGS} ${F3} > ${OUTPUT_FILE}
STATUS=$?
[[ ${STATUS} == 0 ]] || exit 32
cmp ${FEXPECTED} ${OUTPUT_FILE} || exit 31

exit 0
