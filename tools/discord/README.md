# Discord status: the change for Switch Discord Activity

[Switch Discord Activity](https://github.com/saekaze/switch-discord-activity) (by saekaze, MIT licence)
shows any homebrew as "Homebrew". Pepperland NX writes what it is in `sdmc:/config/switchrpc_presence`
while it runs (name, what you are doing, icon and its process id; see `src/tbrb_discord.cpp`).
`switch-discord-activity-homebrew-presence.patch` teaches the module to read that file, for any
homebrew that writes it: started from the Homebrew Menu or as a title (a forwarder). The format is in
the patch's `docs/homebrew-presence.md`.

It applies to that repository at commit `382bb23` (1.1.10):

```sh
git clone https://github.com/saekaze/switch-discord-activity
cd switch-discord-activity && git checkout 382bb23
git apply ../switch-discord-activity-homebrew-presence.patch
```

Built with devkitA64, libnx and the portlibs the module needs (curl with mbedtls, json-c), the
sysmodule builds as usual (`make -C sysmodule`). Not yet tested on a console.

Pepperland NX's own setting: SETTINGS > SYSTEM > Discord Status (`tbrb_discord`); the icon with
`tbrb_discord_icon` (`sunburst`, `flower` or `none`).
