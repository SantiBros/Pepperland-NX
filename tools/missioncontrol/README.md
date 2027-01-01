# Wii Guitar Hero guitars and drums over Bluetooth

`wii-instruments-ae377e6.patch` adds Guitar Hero (Wii) guitars and Guitar Hero World Tour (Wii) drums to
[MissionControl](https://github.com/ndeadly/MissionControl) (GPL-2.0), against its commit `ae377e6`.

- Guitar: green A, red B, yellow Y, blue X, orange L, strum bar on the D-pad, whammy bar on the right stick.
- Drums: green A, red B, yellow Y, blue X, orange cymbal R, kick pedal L.

In Pepperland NX choose SETTINGS > CONTROLS > Instrument: Wii Guitar, Wii Guitar (Bass) or Wii Drums, or set
`tbrb_real_instruments` in `tbrb.toml` (per player: `"on,off"`).

**Not tested with a real instrument or on a console.** The report layout was checked against the Linux
`hid-wiimote` driver's.

To build it: clone MissionControl at that commit with its submodules, `git apply` the patch, and follow its own build
instructions. The whole module builds with it (version name `0.16.2-ae377e6-wii-instruments`).
