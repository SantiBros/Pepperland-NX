# Patches

The port builds against two trees that carry changes of their own. Their full diffs are kept here,
so the source of a release is complete:

- `sdk-rexglue-f5337cdc.diff`: every change to the ReXGlue SDK, against upstream
  https://github.com/rexglue/rexglue-sdk at commit `f5337cdc` (the Switch platform, audio, input,
  the native renderer's shader translator options such as `gpu_specialize_texture_signs`,
  `gpu_implicit_lod_sampling` and `gpu_texture_fetch_params`, `VK_EXT_pipeline_robustness`, and
  the Switch window painting once per guest frame while the game produces them).
  Apply with `git apply` in a clone of that commit.
- `mesa-switch-d4a00ea0ab3.diff`: the changes to the Switch Mesa tree (NVK and NAK), against
  https://github.com/danfromtico/mesa-switch at commit `d4a00ea0ab3`. Two of its hunks only affect
  host (Linux) builds of that tree, used on a PC to read the Switch compiler's shader statistics:
  `nouveau_context.c` (a definition moved before its first use) and the `#else` branch in
  `nvk_nir_lower_descriptors.c` (`NVK_HOST_AS_SWITCH`).
- `0001`-`0006`: older, smaller SDK patches; they are included in the SDK diff above.

Neither diff contains anything from the game.
