#!/bin/bash
# Mesa NVK for the Switch on a plain Linux machine: the steps of mesa-switch's build-switch.sh without
# its Docker image, after tools/build-toolchain-from-source.sh. Used for 1.1.0's build.
#
# Needs: mesa-switch (https://github.com/danfromtico/mesa-switch) at d4a00ea0ab3 in $M with
# patches/mesa-switch-d4a00ea0ab3.diff applied; meson >= 1.7, ninja, python3 mako/yaml/ply, flex,
# bison, glslang-tools; LLVM 18 with libclang, libclc and the SPIR-V translator (Ubuntu: llvm-18-dev
# libclang-18-dev libclc-18-dev libllvmspirvlib-18-dev spirv-tools) for the host tools; rustc with
# bindgen-cli and cbindgen (cargo install), and Rust's standard library for aarch64-unknown-linux-gnu.
# Where rustup can't download that target, build it from the library sources of the same rustc version
# (https://github.com/rust-lang/rust at its tag, library/ with library/backtrace at its pinned commit,
# linked as <sysroot>/lib/rustlib/src/rust/library): in an empty crate,
#   RUSTC_BOOTSTRAP=1 cargo build --release -Zbuild-std=std,panic_abort,panic_unwind \
#     --target aarch64-unknown-linux-gnu
# and copy target/aarch64-unknown-linux-gnu/release/deps/*.rlib to
# <sysroot>/lib/rustlib/aarch64-unknown-linux-gnu/lib/.
#
# The result for -DREXGLUE_SWITCH_NVK_SDK: a folder with lib/libvulkan.a and lib/libnak_rs.a from
# builddir-switch, and empty libexpat.a and libzstd.a (Mesa is built without them; the link line
# names them).
set -e
M=${M:-$HOME/tc/src/mesa-switch}
W=${W:-$HOME/tc}
P=/opt/devkitpro/portlibs/switch
export DEVKITPRO=/opt/devkitpro
export MESA_SWITCH_RUST_TARGET=aarch64-unknown-linux-gnu
step(){ echo "=== $(date +%H:%M:%S) $*"; }

mkdir -p /usr/local/libexec $P/bin $P/lib/pkgconfig
cp $M/bindgen-switch-wrapper.sh /usr/local/libexec/bindgen
cp $M/rustc-switch-wrapper.sh /usr/local/libexec/rustc
cp $M/bindgen-atomic-shim.h /usr/local/libexec/bindgen-atomic-shim.h
chmod +x /usr/local/libexec/bindgen /usr/local/libexec/rustc
cat > $P/bin/aarch64-none-elf-pkg-config <<'EOF'
#!/bin/sh
export PKG_CONFIG_DIR= PKG_CONFIG_PATH= PKG_CONFIG_SYSROOT_DIR=
export PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig
exec /usr/bin/pkg-config --static "$@"
EOF
chmod +x $P/bin/aarch64-none-elf-pkg-config
cp $M/src/gallium/winsys/nouveau/drm/nouveau.h $P/include/
cp $M/src/nouveau/headers/nv_device_info.h $P/include/
if [ ! -f $P/lib/libdl.a ]; then
  cd /tmp && echo "void __mesa_switch_stub_lib(void) {}" > stub_posix.c
  /opt/devkitpro/devkitA64/bin/aarch64-none-elf-gcc -c stub_posix.c -o stub_posix.o
  for L in dl rt util; do /opt/devkitpro/devkitA64/bin/aarch64-none-elf-ar rcs $P/lib/lib${L}.a stub_posix.o; done
fi

cd $M
if [ ! -f builddir-native/.done ]; then
  step native host tools
  printf "[binaries]\nllvm-config = '/usr/lib/llvm-18/bin/llvm-config'\n" > $W/mesa-native.ini
  meson setup builddir-native --wipe --native-file $W/mesa-native.ini \
    -Dvulkan-drivers= -Dgallium-drivers= -Dshader-cache=true -Dplatforms= -Dglx=disabled -Degl=disabled \
    -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dtools=[] -Dllvm=enabled -Dmesa-clc=enabled \
    -Dprecomp-compiler=enabled -Dinstall-mesa-clc=true > $W/mesa-native-cfg.log 2>&1
  ninja -C builddir-native -j2 src/compiler/clc/mesa_clc src/compiler/spirv/vtn_bindgen2 > $W/mesa-native.log 2>&1
  touch builddir-native/.done
fi

export PATH="/usr/local/libexec:$M/builddir-native/src/compiler/clc:$M/builddir-native/src/compiler/spirv:$PATH"
if [ ! -f builddir-switch/build.ninja ]; then
  step configure cross
  printf "[binaries]\nrust = '/root/.cargo/bin/rustc'\nc = 'cc'\ncpp = 'c++'\n" > $W/mesa-build-machine.ini
  meson setup builddir-switch --wipe --cross-file switch_cross_file.txt --native-file $W/mesa-build-machine.ini --prefix=$P --buildtype=release \
    -Doptimization=1 -Db_lto=false -Db_ndebug=true -Dvulkan-drivers=nouveau -Dgallium-drivers=nouveau \
    -Dshader-cache=true -Dgallium-rusticl=false -Dplatforms=switch -Dglx=disabled -Degl=disabled -Dopengl=false \
    -Dgles1=disabled -Dgles2=disabled -Dllvm=disabled -Dshared-glapi=disabled -Dshared-llvm=disabled \
    -Dmesa-clc=system -Dprecomp-compiler=system -Dcpp_rtti=false -Dexpat=disabled > $W/mesa-cross-cfg.log 2>&1
fi
step build cross
ninja -C builddir-switch -j2 \
  src/nouveau/vulkan/libnvk.a src/nouveau/vulkan/libvulkan.a src/vulkan/util/libvulkan_util.a \
  src/compiler/nir/libnir.a src/compiler/libcompiler.a src/compiler/spirv/libvtn.a src/util/libxmlconfig.a \
  src/nouveau/compiler/libnak.a src/nouveau/compiler/libnak_rs.a src/nouveau/nil/libnil.a \
  src/nouveau/nil/liblibnil_format_table.a src/nouveau/mme/libnouveau_mme.a src/nouveau/winsys/libnouveau_ws.a \
  src/nouveau/headers/libnvidia_headers_c.a src/compiler/rust/libcompiler_c_helpers.a src/util/libmesa_util.a \
  src/util/libmesa_util_simd.a src/util/blake3/libblake3.a src/c11/impl/libmesa_util_c11.a > $W/mesa-cross.log 2>&1
step DONE
