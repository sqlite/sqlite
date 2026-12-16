#!/bin/sh
#
# Tests wasm-alloc.c, the memory allocator of the WASM build, by
# running SQLite's native test suite with it. See test-alloc.c for
# how that works.
#
# Usage:
#
#   test-alloc.sh [--stress] [testrunner.tcl arguments...]
#
# The default argument is "veryquick". Use "full" for a thorough test,
# noting that it takes hours. Permutations which compile their own
# binaries, e.g. mdevtest and release, are refused because those
# binaries would not use the allocator being tested.
#
# With --stress, only run the standalone stress test, which takes a few
# seconds and does not require Tcl. It otherwise runs before the test
# suite.
#
# Environment variables:
#
#   BUILD_DIR = where to build and run everything. The default is
#     ext/wasm/bld/test-alloc. It is reused if it already exists. Use
#     another directory for long runs because "make clean" in ext/wasm
#     deletes the default one.
#   CONFIGURE_FLAGS = flags for the configure script. The default is
#     --debug. These have no effect if BUILD_DIR is already configured.
#   CC = the C compiler for the stress test. The test suite uses the
#     one which the configure script finds.
#   MAKE = the make binary.
#   TEST_ALLOC_CHECK = see test-alloc.c.
#
# The exit status is 0 only if all tests pass.
#
die(){
  echo "test-alloc.sh: $*" 1>&2
  exit 1
}

dirLibc=$(cd "$(dirname "$0")" && pwd) || exit
dirTop=$(cd "$dirLibc/../../.." && pwd) || exit
dirBuild=${BUILD_DIR:-$dirLibc/../bld/test-alloc}
make=${MAKE:-make}
# Do not inherit the flags of a make process which runs this script.
unset MAKEFLAGS MFLAGS MAKELEVEL

stressOnly=0
if [ x--stress = "x$1" ]; then
  stressOnly=1
  shift
fi
[ $# -gt 0 ] || set -- veryquick
for arg in "$@"; do
  case "$arg" in
    mdevtest|devtest|sdevtest|release|c|--config)
      die "'$arg' uses binaries which do not include the allocator." ;;
  esac
done

mkdir -p "$dirBuild" && cd "$dirBuild" || exit
dirBuild=$(pwd)

echo "Running the stress test..."
${CC:-cc} -O1 -g -DTEST_ALLOC_MAIN -o stress "$dirLibc/test-alloc.c" || exit
./stress || die "stress test failed"
[ 1 = $stressOnly ] && exit 0

echo "Building testfixture in $dirBuild ..."
if [ ! -f Makefile ]; then
  "$dirTop/configure" ${CONFIGURE_FLAGS:---debug} >configure.log 2>&1 \
    || die "configure failed. See $dirBuild/configure.log"
fi
# Add test-alloc.c to the sources of testfixture. Only replace
# test-alloc.mk if it changes because everything depends on it.
cat >test-alloc.mk.new <<EOM
include Makefile
TESTFIXTURE_SRC += $dirLibc/test-alloc.c
testfixture\$(T.exe): $dirLibc/test-alloc.c $dirLibc/wasm-alloc.c
EOM
cmp -s test-alloc.mk.new test-alloc.mk || cp test-alloc.mk.new test-alloc.mk
$make -f test-alloc.mk testfixture >make.log 2>&1 \
  || die "build failed. See $dirBuild/make.log"

# Ensure that testfixture really uses the allocator.
cat >smoke.tcl <<EOM
sqlite3 db :memory:
db eval {CREATE TABLE t(x); INSERT INTO t VALUES(randomblob(100000))}
db close
EOM
TEST_ALLOC_REPORT=1 ./testfixture smoke.tcl 2>&1 \
  | grep '^test-alloc: [1-9][0-9]* allocations' \
  || die "testfixture does not use the allocator"

mkdir -p run && cd run || exit
echo "Running in $dirBuild/run: testrunner.tcl $*"
../testfixture "$dirTop/test/testrunner.tcl" "$@"
rc=$?
[ 0 = $rc ] || die "testrunner.tcl failed with exit status $rc"
