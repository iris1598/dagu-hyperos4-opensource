#!/usr/bin/env bash
# Portable pure-C Bionic AIDL bridge compiler (zero glibc dependency, Android VNDK 30 ABI)
# Usage:
#   SYSROOT_LIBS=/path/to/vendor_lib64 ./build_bridge.sh <output_binary_name> <src/foo.c>
# Required shared libs in $SYSROOT_LIBS (extracted from dagu stock Android 11/14 vendor/system):
#   libbinder_ndk.so libhidlbase.so libutils.so liblog.so libc.so libm.so libdl.so libc++.so libbase.so libcutils.so libhardware.so
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NAME="$1"
SRC="$2"
SYSROOT_LIBS="${SYSROOT_LIBS:-$SCRIPT_DIR/lib64}"
OUT_DIR="${OUT_DIR:-$SCRIPT_DIR/bin}"
mkdir -p "$OUT_DIR"
OUT="$OUT_DIR/$NAME"

if [ ! -f "$SYSROOT_LIBS/libbinder_ndk.so" ] || [ ! -f "$SYSROOT_LIBS/libhidlbase.so" ]; then
  echo "ERROR: Missing Android Bionic link libraries in SYSROOT_LIBS=$SYSROOT_LIBS" >&2
  echo "Extract libbinder_ndk.so, libhidlbase.so, libutils.so, liblog.so, libc.so, libm.so, libdl.so from stock dagu system/vendor." >&2
  exit 1
fi

CLANG="${CLANG:-clang}"
STRIP="${STRIP:-aarch64-linux-gnu-strip}"
CLANG_INC="$($CLANG -print-resource-dir)/include"

"$CLANG" --target=aarch64-linux-android30 \
  -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function \
  -fPIE -fno-stack-protector -nostdinc -isystem "$CLANG_INC" \
  -I"$SCRIPT_DIR/include" \
  -fuse-ld=lld -pie -Wl,-z,now -Wl,--dynamic-linker=/system/bin/linker64 \
  -nostdlib \
  "$SCRIPT_DIR/src/crtbegin_android.c" \
  "$SCRIPT_DIR/src/hidl_client.c" \
  "$SRC" \
  -L"$SYSROOT_LIBS" \
  -lbinder_ndk -lhidlbase -lutils -llog -lc -lm -ldl \
  -o "$OUT"

"$STRIP" -s "$OUT"

# Strict ABI gate: zero glibc / stack protector symbols
BAD=$(readelf -Ws "$OUT" | grep UND | grep -iE 'GLIBC|__errno_location|__stack_chk' || true)
if [ -n "$BAD" ]; then
  echo "ERROR: Forbidden glibc/stack_chk symbols in $NAME:" >&2
  echo "$BAD" >&2
  exit 1
fi
echo "OK: $OUT ($(stat -c%s "$OUT") bytes)"
