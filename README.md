# Wasteland Survivors — PSP Homebrew prototype

A first playable 3D third-person survival prototype for PSP / PPSSPP, built from the supplied Gas Station and KayKit Adventurers asset packs.

## Included in this starter
- KayKit Knight as the player character (static mesh in this first prototype).
- KayKit Rogue meshes as hostile survivors/enemies.
- Gas Station pack jerry can, pallet cluster and road barrier props.
- Third-person follow camera, analog + D-pad movement, melee attack, enemy pursuit and contact damage.
- PSP GU renderer and a PSP SDK Makefile.

The GLB models are converted to a small PSP-friendly vertex-color triangle format (`.pspm`). This avoids requiring a runtime glTF loader on the PSP.

## Controls
- D-pad / analog stick: move
- X: melee attack
- START: restart the encounter

## Build
This project needs the official PSPSDK toolchain. Install/configure PSPSDK, then from this folder run:

```sh
make
```

The build should produce `EBOOT.PBP`. Copy the entire `WastelandSurvivors` folder (including `assets/`) to:

`/PSP/GAME/WastelandSurvivors/`

Then launch it in PPSSPP or on a PSP.

## Important status
This is the **first playable prototype source project**, not a compiled EBOOT.PBP. The current execution environment does not have `psp-gcc` / PSPSDK installed, so I cannot honestly claim a tested PSP binary yet. The project still needs a PSPSDK build and runtime testing. The first pass uses static character meshes; rigged animation, proper lighting, more locations, inventory, pickups, sound, save data and expanded survival progression are planned next.

## Asset notes
- KayKit Adventurers 2.0 license included in `assets/KayKit-License.txt` (CC0).
- Gas Station pack's included readme is preserved as `assets/Gas-Station-Asset-Readme.txt`.
- The Gas Station pack archive supplied here contains a jerry can, pallet cluster and road barrier models plus sample imagery/textures; it does not include a complete gas station building model.
