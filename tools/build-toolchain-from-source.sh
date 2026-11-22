#!/bin/bash
# devkitA64-equivalent toolchain from GitHub sources, following devkitPro/buildscripts.
set -e
S=/home/claude/tc/src; B=/home/claude/tc/build; prefix=/opt/devkitpro/devkitA64; target=aarch64-none-elf
export PATH=$prefix/bin:$PATH MAKEINFO=true
J=-j2
step(){ echo "=== $(date +%H:%M:%S) $*"; }
if [ ! -f $B/.binutils ]; then step binutils; mkdir -p $B/binutils; cd $B/binutils
  $S/binutils/configure --prefix=$prefix --target=$target --disable-nls --disable-werror --disable-shared --disable-debug --enable-lto --enable-plugins --enable-poison-system-directories --disable-gdb --disable-gdbserver --disable-sim --disable-readline --disable-libdecnumber --disable-gprofng >cfg.log 2>&1
  make $J >make.log 2>&1; make install >inst.log 2>&1; touch $B/.binutils; fi
mkdir -p $B/gcc; cd $B/gcc
if [ ! -f $B/.gcc1 ]; then step gcc-stage1
  CFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" CXXFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" LDFLAGS_FOR_TARGET="" \
  $S/gcc/configure --target=$target --prefix=$prefix --enable-languages=c,c++,lto --with-gnu-as --with-gnu-ld --with-gcc \
    --enable-cxx-flags='-ffunction-sections' --disable-libstdcxx-verbose --enable-poison-system-directories \
    --enable-threads=posix --disable-win32-registry --disable-nls --disable-debug --disable-libmudflap --disable-libssp --disable-libgomp \
    --disable-libstdcxx-pch --enable-libstdcxx-time=yes --enable-libstdcxx-filesystem-ts --with-newlib=yes \
    --with-native-system-header-dir=/include --with-sysroot=$prefix/$target --enable-lto --disable-tm-clone-registry --disable-__cxa_atexit \
    --with-march=armv8 --enable-multilib --with-pkgversion="devkitA64 (from source)" --disable-bootstrap >cfg.log 2>&1
  make $J all-gcc >make1.log 2>&1; make install-gcc >inst1.log 2>&1; touch $B/.gcc1; fi
if [ ! -f $B/.newlib ]; then step newlib; mkdir -p $B/newlib; cd $B/newlib
  CFLAGS_FOR_TARGET="-O2 -ffunction-sections -fdata-sections" $S/newlib/configure --disable-newlib-supplied-syscalls --enable-newlib-mb --disable-newlib-wide-orient --enable-newlib-register-fini --target=$target --prefix=$prefix >cfg.log 2>&1
  make $J >make.log 2>&1; make install -j1 >inst.log 2>&1; touch $B/.newlib; fi
cd $B/gcc
if [ ! -f $B/.gcc2 ]; then step gcc-stage2; make $J >make2.log 2>&1; make install-strip >inst2.log 2>&1; touch $B/.gcc2; fi
step DONE
