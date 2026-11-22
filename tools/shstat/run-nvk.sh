#!/bin/sh
# Runs a command on NVK (host build of the Switch's Mesa tree) with the nouveau drm-shim
# pretending to be the Tegra X1 GPU (GM20B, chipset 0x12b).
D=$(dirname "$0")
LD_PRELOAD=/home/claude/sw/mesa/builddir-hostshim/src/nouveau/drm-shim/libnouveau_noop_drm_shim.so \
NVK_HOST_AS_SWITCH=${NVK_HOST_AS_SWITCH:-1} NOUVEAU_CHIPSET=${NOUVEAU_CHIPSET:-12b} VK_ICD_FILENAMES=$D/nvk_icd.json "$@"
