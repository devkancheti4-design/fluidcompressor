#!/bin/sh
# build_fast.sh -- build ./fluidfast (FluidFast variant: word transform + libbsc 3.4.0, parallel blocks) on macOS or
# Linux. -fwrapv is required: the integer laws assume 32-bit wraparound.
set -e
cd "$(dirname "$0")"
mkdir -p build/libbsc
for f in $(find third_party/libbsc/libbsc -name '*.cpp'); do
  ${CXX:-c++} -O2 -w -c "$f" -o "build/libbsc/$(basename "$f" .cpp).o"
done
${CC:-cc} -O2 -w -c third_party/libbsc/libbsc/bwt/libsais/libsais.c -o build/libbsc/libsais.o
${CC:-cc} -std=c11 -O2 -fwrapv -w -Ithird_party/libbsc -Isrc/fast src/fast/fluidfast.c build/libbsc/*.o -o fluidfast -lpthread -lstdc++
${CC:-cc} -std=c11 -O2 -fwrapv -w proofs/fast_prove.c -o build/fast_prove && ./build/fast_prove
echo "built ./fluidfast"
# fluidlog: logs and AI transcripts (needs libzstd: brew install zstd / apt install libzstd-dev)
ZI=${ZSTD_INC:-$( [ -d /opt/homebrew/include ] && echo /opt/homebrew/include || echo /usr/include )}
ZL=${ZSTD_LIB:-$( [ -d /opt/homebrew/lib ] && echo /opt/homebrew/lib || echo /usr/lib )}
${CC:-cc} -std=c11 -O2 -fwrapv -w -Ithird_party/libbsc -Isrc/fast -I$ZI src/fast/fluidlog.c build/libbsc/*.o -o fluidlog -L$ZL -lzstd -llzma -lpthread -lstdc++ -lm
${CC:-cc} -std=c11 -O2 -fwrapv -w proofs/log_prove.c -o build/log_prove && ./build/log_prove
echo "built ./fluidlog"
