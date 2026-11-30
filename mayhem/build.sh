#!/usr/bin/env bash
# mayhem/build.sh — OVMS3 is ESP32 firmware with no host build, so the fuzzed components are
# compiled directly from vehicle/OVMS.V3/components against the small host shims in mayhem/shim/
# (stand-ins for ESP-IDF headers only; no upstream code is replaced).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
C="$SRC/vehicle/OVMS.V3/components"
M="$SRC/mayhem"
OUT="$M/build"            # gitignored (mayhem/.gitignore)
mkdir -p "$OUT"

TELNET_INC=(-I"$M/shim/libtelnet" -I"$C/libtelnet/include")
MICRORL_INC=(-I"$M/shim/common" -I"$C/microrl")
FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS"

# SanCov on the project objects and harnesses; the engine itself is linked per binary below.
COV_FLAGS="-fsanitize=fuzzer-no-link"

# Fuzz builds: project sources + harness all with sanitizers, coverage and DWARF 3.
$CXX $FLAGS -c "$M/lsan_off.cc" -o "$OUT/lsan_off.o"
$CC $FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
$CC $FLAGS $COV_FLAGS "${TELNET_INC[@]}" -c "$C/libtelnet/src/libtelnet.c" -o "$OUT/libtelnet.o"
$CC $FLAGS $COV_FLAGS "${MICRORL_INC[@]}" -c "$C/microrl/microrl.c" -o "$OUT/microrl.o"
$CC $FLAGS $COV_FLAGS "${TELNET_INC[@]}" -c "$M/harnesses/fuzz_libtelnet.c" -o "$OUT/fuzz_libtelnet.o"
$CC $FLAGS $COV_FLAGS "${MICRORL_INC[@]}" -c "$M/harnesses/fuzz_microrl.c" -o "$OUT/fuzz_microrl.o"

# DBC loader: generate the bison parser + flex tokeniser as components/dbc/component.mk does,
# into the gitignored build dir, then compile the module against the host shims.
D="$C/dbc/src"
GEN="$OUT/dbc-gen"
mkdir -p "$GEN"
bison -o "$GEN/dbc_parser.cpp" -d "$D/dbc_parser.y"
flex -o "$GEN/dbc_tokeniser.cpp" --header-file="$GEN/dbc_tokeniser.hpp" "$D/dbc_tokeniser.l"
DBC_INC=(-I"$M/shim/dbc" -I"$D" -I"$GEN" -I"$SRC/vehicle/OVMS.V3/main")
DBC_SRCS=("$D/dbc.cpp" "$D/dbc_number.cpp" "$GEN/dbc_parser.cpp" "$GEN/dbc_tokeniser.cpp" "$M/shim/dbc/ovms_shim_globals.cpp")
DBC_OBJS=()
for s in "${DBC_SRCS[@]}"; do
  o="$OUT/dbc_$(basename "${s%.cpp}").o"
  $CXX $FLAGS $COV_FLAGS -Wno-unused-function "${DBC_INC[@]}" -c "$s" -o "$o"
  DBC_OBJS+=("$o")
done
$CXX $FLAGS $COV_FLAGS "${DBC_INC[@]}" -c "$M/harnesses/fuzz_dbc.cpp" -o "$OUT/fuzz_dbc.o"
$CXX $FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz_dbc.o" "${DBC_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_dbc"
$CXX $FLAGS "$OUT/standalone_main.o" "$OUT/fuzz_dbc.o" "${DBC_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_dbc-standalone"

# CAN log stream parsers: the real can/canformat/ovms_command/... headers compile against the
# FreeRTOS/ESP-IDF header shims in mayhem/shim/can; ovms_can_host.cpp defines the few firmware
# objects they link against (no buses, no-op command registration). canformat_raw.cpp is left
# out: it casts a pointer to int (canformat_raw.cpp:80), which is ill-formed on a 64-bit host.
# -fno-sanitize=vptr: UBSan's vptr check needs the typeinfo of canbus/OvmsCommand/canlogconnection,
# whose key functions live in firmware sources (can.cpp, ovms_command.cpp, canlog.cpp) not built here.
V="$SRC/vehicle/OVMS.V3"
CAN_INC=(-I"$M/shim/can" -I"$V/main" -I"$C/can/src" -I"$C/pcp" -I"$C/id_filter/src" -I"$C/ovms_buffer/src" -I"$C/microrl" -I"$C/dbc/src")
CAN_SRCS=("$C/can/src/canformat.cpp" "$C/can/src/canformat_crtd.cpp" "$C/can/src/canformat_gvret.cpp"
          "$C/can/src/canformat_lawicel.cpp" "$C/can/src/canformat_pcap.cpp" "$C/can/src/canformat_panda.cpp"
          "$C/can/src/canformat_canswitch.cpp" "$C/ovms_buffer/src/ovms_buffer.cpp" "$M/shim/can/ovms_can_host.cpp")
CAN_FLAGS="-std=gnu++17 -fno-sanitize=vptr"
CAN_OBJS=()
for s in "${CAN_SRCS[@]}"; do
  o="$OUT/can_$(basename "${s%.cpp}").o"
  $CXX $FLAGS $COV_FLAGS $CAN_FLAGS "${CAN_INC[@]}" -c "$s" -o "$o"
  CAN_OBJS+=("$o")
done
$CXX $FLAGS $COV_FLAGS $CAN_FLAGS "${CAN_INC[@]}" -c "$M/harnesses/fuzz_canformat.cpp" -o "$OUT/fuzz_canformat.o"
$CXX $FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz_canformat.o" "${CAN_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_canformat"
$CXX $FLAGS "$OUT/standalone_main.o" "$OUT/fuzz_canformat.o" "${CAN_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_canformat-standalone"

# GSM 07.10 mux decoder: same header shims; ovms_cellular_host.cpp stands in for the modem
# object (storage only, tx/IncomingMuxData no-ops). sdkconfig.h carries the Kconfig default
# the file uses (the firmware build force-includes sdkconfig.h).
MUX_INC=("${CAN_INC[@]}" -I"$C/ovms_cellular/src")
MUX_SRCS=("$C/ovms_cellular/src/gsmmux.cpp" "$C/ovms_buffer/src/ovms_buffer.cpp" "$M/shim/can/ovms_cellular_host.cpp")
MUX_FLAGS="$CAN_FLAGS -include sdkconfig.h"
MUX_OBJS=()
for s in "${MUX_SRCS[@]}"; do
  o="$OUT/mux_$(basename "${s%.cpp}").o"
  $CXX $FLAGS $COV_FLAGS $MUX_FLAGS "${MUX_INC[@]}" -c "$s" -o "$o"
  MUX_OBJS+=("$o")
done
$CXX $FLAGS $COV_FLAGS $MUX_FLAGS "${MUX_INC[@]}" -c "$M/harnesses/fuzz_gsmmux.cpp" -o "$OUT/fuzz_gsmmux.o"
$CXX $FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz_gsmmux.o" "${MUX_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_gsmmux"
$CXX $FLAGS "$OUT/standalone_main.o" "$OUT/fuzz_gsmmux.o" "${MUX_OBJS[@]}" "$OUT/lsan_off.o" -o "$OUT/fuzz_gsmmux-standalone"

for t in libtelnet microrl; do
  $CXX $FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz_$t.o" "$OUT/$t.o" "$OUT/lsan_off.o" -o "$OUT/fuzz_$t"
  $CXX $FLAGS "$OUT/standalone_main.o" "$OUT/fuzz_$t.o" "$OUT/$t.o" "$OUT/lsan_off.o" -o "$OUT/fuzz_$t-standalone"
done

# Test build (normal flags): known-answer self-test over the same sources.
$CC -O1 $COVERAGE_FLAGS "${TELNET_INC[@]}" "${MICRORL_INC[@]}" \
  "$M/tests/selftest.c" "$C/libtelnet/src/libtelnet.c" "$C/microrl/microrl.c" -o "$OUT/selftest"
$CXX -O1 $COVERAGE_FLAGS -Wno-unused-function "${DBC_INC[@]}" "$M/tests/dbc_selftest.cpp" "${DBC_SRCS[@]}" -o "$OUT/dbc_selftest"
$CXX -O1 -std=gnu++17 $COVERAGE_FLAGS "${CAN_INC[@]}" "$M/tests/canformat_selftest.cpp" "${CAN_SRCS[@]}" -o "$OUT/canformat_selftest"
$CXX -O1 $MUX_FLAGS $COVERAGE_FLAGS "${MUX_INC[@]}" "$M/tests/gsmmux_selftest.cpp" "${MUX_SRCS[@]}" -o "$OUT/gsmmux_selftest"
echo "build.sh: done"
