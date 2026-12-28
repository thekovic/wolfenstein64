# Wolfenstein 64

A port of Wolfenstein 3D and Spear of Destiny to the Nintendo 64,
adapted from [Wolf4SDL](https://github.com/11001011101001011/Wolf4SDL) and
using [libdragon](https://libdragon.dev/).

## Features

- Analog movement with the control stick
- One slot save/load using SRAM
- N64 Mouse support
- Cheat menu

## Download

ROMs built from the shareware versions of the game are included in the repository:

- [wolfdemo.z64](./wolfdemo64.z64?raw=1)
- [speardemo.z64](./speardemo64.z64?raw=1)

## Building

[Libdragon
Preview](https://github.com/DragonMinded/libdragon/wiki/Preview-branch) is
required. See the [Install
Instructions](https://github.com/DragonMinded/libdragon/wiki/Installing-libdragon)
for how to set it up. Ensure your `N64_INST` environment variable is set to the
libdragon install path.

To build the full version of Wolfenstein or Spear
([GOG](https://www.gog.com/en/game/wolfenstein_3d),
[Steam](https://store.steampowered.com/app/2270/Wolfenstein_3D/),
[Humble](https://www.humblebundle.com/store/wolfenstein-3d)), the data
files must be copied from the game's installation folder into the wolf64 `data`
folder. The filenames of each of them must be all lowercase.

| Game | Required Files |
|-:|-|
| Wolfenstein      | audiohed.wl6 audiot.wl6 gamemaps.wl6 maphead.wl6 vgadict.wl6 vgagraph.wl6 vgahead.wl6 vswap.wl6 |
| Spear of Destiny | audiohed.sod audiot.sod gamemaps.sod maphead.sod vgadict.sod vgagraph.sod vgahead.sod vswap.sod |

Data files from the shareware demo versions are provided already in the `data`
folder.

Then use one of these commands to build the appropriate ROM.

```sh
make GAME=wolf
make GAME=spear
make GAME=wolfdemo
make GAME=speardemo
```

## Controls

| Input | Command |
|-:|-|
| A | Strafe |
| B | Use |
| Z | Attack |
| R | Run |
| L | Map |
| Start | Menu |
| Control Stick | Move/Turn |
| C-Left/C-Right | Strafe |
| C-Up/C-Down | Switch Weapons |
| D-Pad Up + Right (diagonal press) | Show/hide performance overlay |
| D-Pad Left/Right (overlay visible) | Previous/next performance page instead of turning |

The overlay starts hidden and works in menus as well as in play. TIME shows
mean/min/max over 32 presentations, not the display refresh rate. Menus
only present on redraws, so their frame intervals include time between
redraws. CPU time is estimated by subtracting framebuffer and RDP waits and
tic idle. HUD work can occur inside game logic, and OPL time is part of
audio mix time. The RDP counters cover the time between completed frames
(ares only emulates the clock counter). The footer measures drawing and
submitting the overlay, not its sampling work or the RDP's execution time.
MEMORY's low-water mark samples the heap once per presentation while shown.

## See Also

Other classic id software games with open source N64 ports:

- [Omnispeak64](https://github.com/Ryzee119/Omnispeak64)
- [libdragonDOOM](https://github.com/thekovic/LibdragonDOOM)
