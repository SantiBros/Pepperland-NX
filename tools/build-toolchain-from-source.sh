#!/bin/bash
# The Switch toolchain from GitHub sources on a plain Linux machine, following devkitPro/buildscripts:
# devkitA64 (binutils, GCC, newlib), devkitPro's rules and tools, libnx and zlib. Used for 1.1.0's build.
#
# Sources, cloned into $S (each folder named as below), at the versions used:
#   binutils        https://github.com/devkitPro/binutils-gdb    binutils-2_46
#   gcc             https://github.com/gcc-mirror/gcc            releases/gcc-16.1.0
#   newlib          https://github.com/devkitPro/newlib          57bd8e1
#   devkita64-rules https://github.com/devkitPro/devkita64-rules v1.1.1
#   general-tools   https://github.com/devkitPro/general-tools   v1.4.4
#   switch-tools    https://github.com/switchbrew/switch-tools   v1.13.1   (needs liblz4-dev)
#   libnx           https://github.com/switchbrew/libnx          v4.12.0
#   zlib            https://github.com/madler/zlib               v1.3.1
# Each step leaves a marker in $B, so the script can be run again after an interruption.
# Mesa (NVK) is tools/build-mesa-switch.sh.
set -e
S=${S:-$HOME/tc/src}; B=${B:-$HOME/tc/build}
export DEVKITPRO=${DEVKITPRO:-/opt/devkitpro}
prefix=$DEVKITPRO/devkitA64; target=aarch64-none-elf
export PATH=$DEVKITPRO/tools/bin:$prefix/bin:$PATH MAKEINFO=true
J=-j$(nproc)
step(){ echo "=== $(date +%H:%M:%S) $*"; }
mkdir -p $B
if [ ! -f $B/.binutils ]; then step binutils; mkdir -p $B/binutils; cd $B/binutils
  [ -f Makefile ] || $S/binutils/configure --prefix=$prefix --target=$target --disable-nls --disable-werror --disable-shared --disable-debug --enable-lto --enable-plugins --enable-poison-system-directories --disable-gdb --disable-gdbserver --disable-sim --disable-readline --disable-libdecnumber --disable-gprofng >cfg.log 2>&1
  make $J >make.log 2>&1; make install >inst.log 2>&1; touch $B/.binutils; fi
mkdir -p $B/gcc; cd $B/gcc
if [ ! -f $B/.gcc1 ]; then step gcc-stage1
  [ -f Makefile ] || CFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" CXXFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" LDFLAGS_FOR_TARGET="" \
  $S/gcc/configure --target=$target --prefix=$prefix --enable-languages=c,c++,lto --with-gnu-as --with-gnu-ld --with-gcc \
    --enable-cxx-flags='-ffunction-sections' --disable-libstdcxx-verbose --enable-poison-system-directories \
    --enable-threads=posix --disable-win32-registry --disable-nls --disable-debug --disable-libmudflap --disable-libssp --disable-libgomp \
    --disable-libstdcxx-pch --enable-libstdcxx-time=yes --enable-libstdcxx-filesystem-ts --with-newlib=yes \
    --with-native-system-header-dir=/include --with-sysroot=$prefix/$target --enable-lto --disable-tm-clone-registry --disable-__cxa_atexit \
    --with-march=armv8 --enable-multilib --with-pkgversion="devkitA64 (from source)" --disable-bootstrap >cfg.log 2>&1
  make $J all-gcc >make1.log 2>&1; make install-gcc >inst1.log 2>&1; touch $B/.gcc1; fi
if [ ! -f $B/.newlib ]; then step newlib; mkdir -p $B/newlib; cd $B/newlib
  [ -f Makefile ] || CFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" $S/newlib/configure --disable-newlib-supplied-syscalls --enable-newlib-mb --disable-newlib-wide-orient --enable-newlib-register-fini --target=$target --prefix=$prefix >cfg.log 2>&1
  make $J >make.log 2>&1; make install -j1 >inst.log 2>&1; touch $B/.newlib; fi
cd $B/gcc
if [ ! -f $B/.gcc2 ]; then step gcc-stage2; make $J >make2.log 2>&1; make install-strip >inst2.log 2>&1; touch $B/.gcc2; fi
if [ ! -f $B/.limits ]; then step "GCC's limits.h"
  # Stage 1 was built before newlib's headers existed, so GCC's own limits.h doesn't go on to
  # newlib's (no PATH_MAX, which libnx needs). The same three pieces GCC joins when it finds them.
  L=$($prefix/bin/$target-gcc -print-file-name=include/limits.h)
  cat $S/gcc/gcc/limitx.h $S/gcc/gcc/glimits.h $S/gcc/gcc/limity.h > "$L"; touch $B/.limits; fi
if [ ! -f $B/.rules ]; then step rules; cp $S/devkita64-rules/base_rules $S/devkita64-rules/base_tools $prefix/; touch $B/.rules; fi
if [ ! -f $B/.general-tools ]; then step general-tools; cd $S/general-tools
  ./autogen.sh >/dev/null 2>&1; ./configure --prefix=$DEVKITPRO/tools >/dev/null; make $J >/dev/null; make install >/dev/null; touch $B/.general-tools; fi
if [ ! -f $B/.switch-tools ]; then step switch-tools; cd $S/switch-tools
  ./autogen.sh >/dev/null 2>&1; ./configure --prefix=$DEVKITPRO/tools >/dev/null; make $J >/dev/null; make install >/dev/null; touch $B/.switch-tools; fi
if [ ! -f $B/.libnx ]; then step libnx; make -C $S/libnx/nx $J >$B/libnx.log 2>&1; make -C $S/libnx/nx install >>$B/libnx.log 2>&1; touch $B/.libnx; fi
if [ ! -f $B/.zlib ]; then step zlib; mkdir -p $B/zlib; cd $B/zlib
  CHOST=$target CFLAGS="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -O2 -ffunction-sections -D__SWITCH__" \
    $S/zlib/configure --static --prefix=$DEVKITPRO/portlibs/switch >cfg.log 2>&1
  make $J libz.a >make.log 2>&1; make install >inst.log 2>&1; touch $B/.zlib; fi
step DONE
