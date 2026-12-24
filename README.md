# Vice Motor Vault

<img src="assets/ui-logo.png" width="96" alt="Vice Motor Vault emblem">

Vice Motor Vault is a vehicle spawner for GTA VI Story Mode running through VODKA. Browse the catalog, spawn vehicles in front of your character, and keep a shortlist of favorites.

## [Download the mod](https://github.com/PedroFlaminio/vice-motor-vault/releases/latest)

| File | For |
| --- | --- |
| `vice-motor-vault-*-full.zip` | First install. Includes the ModSDK runtime. |
| `vice-motor-vault-*.zip` without `full` | Updates, or if you already have the ModSDK runtime. |

The green **Code** button only gives the source code, which does not install.

## Screenshots

| Special Vehicles | Police |
| --- | --- |
| ![Special Vehicles grid with the Buttermilk Comet Retro marked as a favorite](docs/screenshots/special-vehicles.png) | ![Police vehicle cards showing patrol cars and tactical vehicles](docs/screenshots/police-vehicles.png) |
| **Boats** | **Planes** |
| ![Boat gallery with the Speeder 700 GT in focus](docs/screenshots/boats.png) | ![Aircraft gallery with the Dodo card in focus](docs/screenshots/planes.png) |

## Requirements

- GTA VI, game build `1794606036` (1.0.2.1), running through **VODKA**.
- The **ModSDK 1.7.1 runtime**, which loads the mod. The `full` zip already includes it.

## Install

1. Close the game. In the VODKA launcher, open **Mods → Open folder**.
2. First install: extract everything from the `full` zip there. The `modsdk.dll` file must stay beside the `modsdk` folder.
3. If you already have the ModSDK runtime, use the smaller zip instead and extract its `vice_motor_vault` folder into `modsdk\mods\`. This keeps your current ModSDK version. Either way, the final DLL path is `mods\modsdk\mods\vice_motor_vault\vice_motor_vault.dll`.
4. Open **Vice Motor Vault** with **Home**. To disable the ModSDK Quick Menu keyboard shortcut, set **Mods → Quick menu → Open with keyboard** to **Off**, or set `open_key = "Off"` in `mods\modsdk\settings.toml` with the game closed.

## Controls

- The menu defaults to **English (US)**. Select **English** or **Português** next to its flag, or press **LB / L1** for English and **RB / R1** for Brazilian Portuguese. Your choice is saved between sessions.
- Click a **vehicle card** or **search result** to spawn it. Click its **star** to add or remove a favorite. A filled gold star marks a favorite.
- A loading card shows the selected vehicle and the current stage. The menu closes automatically when the vehicle is ready, including custom builds. If spawning fails, the menu stays open and shows the error.
- With a controller, use the directional pad or left stick to navigate. Move right to enter the vehicle list or card grid. Move left from the list or the first grid column to return to categories.
- Press **A / Cross** on a selected vehicle to spawn it, **X / Square** to toggle its favorite status, or **B / Circle** to close the menu. **Home** and **Esc** also close it.
- Toggle **Infinite fuel** with the checkbox or **Y / Triangle**. It starts off each session.

## Vehicles and lists

- **All Vehicles**, at the bottom of the menu, shows a searchable list. Categories show illustrated cards with a neon-purple focus outline. The first available category opens by default.
- **Recents** keeps the last 12 distinct vehicles or variants you spawned. Spawning one again moves it to the top.
- **Favorites** and **Recents** appear only when they have entries. Both lists are stored alongside the language preference in `vehicle-lists.txt` in the installed mod directory.
- **Police** includes factory police variants. [Preset reference](https://kerosene.gg/research/vehicles/models-and-variants/)
- **Special Vehicles** includes ten Standout variants. The mod queries the game for their presets and can apply identified liveries and parts separately. The status line reports when the game confirms only part of the appearance. [Vehicle configuration catalog](https://six.mics.dev/vehicle-mods) · [Customization API reference](https://raw.githubusercontent.com/letilav0/VISE/main/docs/re-deep/vehicle-paints-cosmetics-1.0.2.1.md)
- **Batmobile / Batmóvel** starts with the Tsunami Zorrusso preset. Its upgrades include the Classic Muscle Setup, Atomic Advanced Off-Road Tires with tire armor, turbo, level 3 transmission, roll cage, matte black finish, dark windows, green headlight tint, and the Modern Tall Wing. The mod fits Classic Muscle rims separately from the stance kit. Wait for the build message before inspecting the vehicle. If a part cannot be verified, the menu warns you and `mod.log` lists the requested and active items. The game calculates the performance ratings.

Vehicles spawn about 5.8 meters in front of your character. For boats and personal watercraft, face nearby water. Vehicles with tanks spawn with a full tank, and the mod removes supported trackers when you enter a vehicle it spawned.

The panel opens in the center and keeps the gameplay camera in place during free roam. Drag the title to move the panel.

## Known issues

- Other game builds are not supported.
- Boats and personal watercraft need nearby water in front of you.
- Some Special Vehicles may appear with only part of their custom look. The status line tells you when this happens.
- **Home** can also open the ModSDK Quick Menu. Step 4 of [Install](#install) shows how to turn that shortcut off.
- Versions before 2.9.0 used a folder named `veiculos_vodka`. Delete it when updating, or both versions will load. To keep your favorites, first copy its `veiculos-listas.txt` into the `vice_motor_vault` folder and rename it to `vehicle-lists.txt`.

## Build from source

Use Windows x64, Visual Studio 2022 with the C++ toolset, CMake 3.24 or newer, Python 3, and the ModSDK 1.7.1 SDK. Run the following from a Developer PowerShell prompt in the repository root.

```powershell
$modSdk = 'C:\path\to\modsdk-1.7.1-sdk'
cmake -S . -B build -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$modSdk" "-DMODSDK_NATIVES_JSON=$modSdk/share/modsdk/natives.json"
cmake --build build
```

Install the folder at `build\out\mods\vice_motor_vault\`. This project targets game build `1794606036` (1.0.2.1).

## Card artwork

The cards use generated studio illustrations and work offline. The `assets/cards-*.png` and `assets/individual-*.png` files contain tiled artwork. The `assets/police-*.png` and `assets/special-*.png` files are individual portraits. The `image-prompts-*.md` files document the image prompts. Vehicle classes and codes were checked against the [GTA VI data dumps](https://github.com/DurtyFree/gta-vi-data-dumps).

The logo and button icons are generated PNGs with transparency. They are bundled in the `assets/ui-*.png` files.

PlayStation legend glyphs are authored as `assets/ui-ps-*.svg` files. The game loads their transparent PNG exports through the same image loader as the menu artwork.
