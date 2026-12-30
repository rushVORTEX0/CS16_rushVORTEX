<div align="center">

# 🎯 CS16_rushVORTEX

**Custom Counter-Strike 1.6 Engine, Tactical HUD, In-Game Skin Changer & Procedural Asset Pipeline built on Xash3D FWGS**

![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![C#](https://img.shields.io/badge/C%23-239120?style=for-the-badge&logo=csharp&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?style=for-the-badge&logo=python&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![Engine](https://img.shields.io/badge/Engine-Xash3D%20FWGS-0F172A?style=for-the-badge)

[![Download Release](https://img.shields.io/badge/Download-v1.0.3%20Windows%20(197%20MB)-059669?style=for-the-badge&logo=github&logoColor=white)](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest)

*Developed by [@rushVORTEX0](https://github.com/rushVORTEX0) from Türkiye 🇹🇷*

</div>

---

## ✨ Overview

**CS16_rushVORTEX** is a custom Counter-Strike 1.6 client & modding suite built on top of **Xash3D FWGS** (`cs16-client`). It modernizes the classic CS 1.6 experience with a redesigned tactical HUD, an integrated in-game skin changer and UI menu system, a native Win32 C++ proxy hook, and an automated Python/C++ asset generation pipeline.

---

## 🚀 Key Features

- **🎨 In-Game Skin Changer & Custom UI Menus**
  - Custom client-side skin system (`cl_dll/skin_changer.cpp`, `cl_dll/skin_changer.h`) integrated with `StudioModelRenderer.cpp`.
  - Dedicated **Skin Changer** (`menus/SkinChanger.cpp`) and **Gameplay** (`menus/Gameplay.cpp`) menus inside `mainui_cpp`, alongside customized crosshair, main menu, and UI controls.
- **🖥️ Modern Tactical HUD**
  - Custom `tactical_hud.cpp` / `tactical_hud.h` overhaul plus enhanced radar, scoreboard, sniper scope, health, armor, ammo, money, timer, and death feed modules.
- **⚙️ Native C++ Proxy Module (`src/hasar_proxy`)**
  - Custom Win32 DLL proxy (`hasar_proxy.cpp`, `hasar_proxy.def`, `exports.inc`) for intercepting and extending gameplay & damage mechanics.
- **🧪 Procedural Asset Generation Pipeline (`src/tools`)**
  - Automated **Python** and **C++** generators for custom weapon skins (including Valorant-inspired finishes), knives, gloves, skyboxes, UI assets, and audio:
    - `generate_skins.py` / `generate_valorant_skins.cpp`
    - `generate_knives.py` / `generate_gloves.py`
    - `generate_skyboxes.cpp` / `generate_ui_assets.py` / `generate_sounds.py`
- **🚀 Native Windows EXE Launchers (`src/launcher`)**
  - **`CS16_rushVORTEX.exe`** — Native C# Windows executable with embedded icon that launches the game directly with no console window flash.
  - **`CS16_rushVORTEX_Server.exe`** — One-click dedicated LAN server launcher (16 players, `de_dust2`, port `27015`).

---

## ⬇️ Quick Play (Windows)

1. Download **`CS16_rushVORTEX-v1.0.3-win64.7z`** (~197 MB) from the [**Latest Release**](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest).
2. Extract the archive to any folder (Windows 11 Explorer, 7-Zip, or WinRAR).
3. Double-click **`CS16_rushVORTEX.exe`** to open the modern Launcher UI (press **`H`** or **`INS`** in-game for the Quick Command Menu!).

---

## 📁 Project Structure

```text
CS16_rushVORTEX/
├── src/
│   ├── cs16-client/             # Custom Xash3D FWGS CS 1.6 client & mainui_cpp
│   │   ├── cl_dll/              # Tactical HUD, Skin Changer & client rendering hooks
│   │   └── 3rdparty/mainui_cpp/ # Custom UI menus (SkinChanger, Gameplay, Crosshair)
│   ├── hasar_proxy/             # Native C++ Win32 DLL proxy module
│   ├── launcher/                # Native C# Windows EXE launchers (Game & LAN Server)
│   └── tools/                   # Python & C++ procedural skin/knife/glove/skybox/audio generators
```

---

## 🛠️ Building & Running

> **Note:** Proprietary Counter-Strike 1.6 / Half-Life game assets (`cstrike/` and `valve/`) and compiled engine binaries (`xash3d.exe`, `.dll`, `.pdb`) are excluded from this repository. You must provide your own legal copy of the game assets and Xash3D FWGS runtime binaries.

### 1. Build `cs16-client`
```bash
cd src/cs16-client
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### 2. Run Procedural Asset Generators (Optional)
```bash
python src/tools/generate_skins.py
python src/tools/generate_knives.py
python src/tools/generate_gloves.py
```

### 3. Launch
Place the compiled binaries alongside your `cstrike/` and `valve/` directories and run:
- **`CS16_rushVORTEX.exe`** to start the game
- **`CS16_rushVORTEX_Server.exe`** to host a local LAN server

---

## 👤 Author

**[@rushVORTEX0](https://github.com/rushVORTEX0)** — Software Developer from Türkiye 🇹🇷
