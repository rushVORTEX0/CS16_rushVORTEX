<div align="center">

<a href="https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest">
  <img src="docs/images/banner.jpg" alt="CS16_rushVORTEX — Counter-Strike 1.6 Enhanced Edition" width="100%" />
</a>

<br/><br/>

[![Download Release](https://img.shields.io/badge/⬇️%20DOWNLOAD%20v1.0.4-Windows%20x64%20(197%20MB)-059669?style=for-the-badge)](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest)
[![GitHub Downloads](https://img.shields.io/github/downloads/rushVORTEX0/CS16_rushVORTEX/total?style=for-the-badge&color=F5A623&label=Downloads)](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases)
[![GitHub Stars](https://img.shields.io/github/stars/rushVORTEX0/CS16_rushVORTEX?style=for-the-badge&color=38BDF8)](https://github.com/rushVORTEX0/CS16_rushVORTEX/stargazers)

![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![C#](https://img.shields.io/badge/C%23-239120?style=for-the-badge&logo=csharp&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?style=for-the-badge&logo=python&logoColor=white)
![Engine](https://img.shields.io/badge/Engine-Xash3D%20FWGS-0F172A?style=for-the-badge)

*Built by [@rushVORTEX0](https://github.com/rushVORTEX0) from Türkiye 🇹🇷*

</div>

---

## ✨ Visual Overview

<div align="center">
  <img src="docs/images/features_showcase.jpg" alt="CS16_rushVORTEX Core Features" width="100%" />
</div>

---

## ⬇️ Quick Play (English) / Hızlı Başlangıç (🇹🇷 Türkçe)

| 🇬🇧 English | 🇹🇷 Türkçe |
| :--- | :--- |
| 1. Download **`CS16_rushVORTEX-v1.0.4-win64.7z`** (~197 MB) from [**Latest Release**](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest). | 1. [**Son Sürüm**](https://github.com/rushVORTEX0/CS16_rushVORTEX/releases/latest) sayfasından **`CS16_rushVORTEX-v1.0.4-win64.7z`** (~197 MB) dosyasını indirin. |
| 2. Extract to any folder (Windows 11 Explorer, 7-Zip, or WinRAR). | 2. Windows 11 Dosya Gezgini, 7-Zip veya WinRAR ile bir klasöre çıkarın. |
| 3. Double-click **`CS16_rushVORTEX.exe`** to open the Launcher & play! | 3. **`CS16_rushVORTEX.exe`** dosyasına çift tıklayıp Launcher'dan **PLAY CS 1.6** butonuna basın! |
| 4. Press **`H`** or **`INS`** anytime in-game for the **Quick Command Menu**. | 4. Oyun içinde istediğiniz zaman **`H`** veya **`INS`** tuşuna basıp **Hızlı Komut Menüsü**nü açın. |

---

## 🚀 Key Features

- **🖥️ Modern Dark-Tactical Desktop Launcher (`CS16_rushVORTEX.exe`)**
  - Pick **Resolution**, **Fullscreen / Windowed**, **Low-PC Ultra FPS Mode**, **Live Perf Overlay**, and **High CPU Priority** before launching.
  - 1-click **LAN Server** launcher, built-in **Recorded Demos (Replay Manager)**, and **Automatic GitHub Update Checker**.
- **🎨 3D In-Game Skin, Knife, Glove & Skybox Changer**
  - Interactive drag-to-rotate 3D preview (`menus/SkinChanger.cpp`, `cl_dll/skin_changer.cpp`) with procedural Python/C++ skin, knife, glove, and skybox generators.
- **📊 Modern CS2-Style Tactical HUD & Live Perf Overlay**
  - Clean vector HUD (`cl_dll/tactical_hud.cpp`), redesigned scoreboard, crosshair studio with live preview, and toggleable color-coded **FPS | Frame Time (ms) | PING** overlay (`cl_perf_overlay`).
- **⚡ Zero Input Lag & Low-PC Optimization**
  - Pre-tuned `autoexec.cfg`, `config.cfg`, and `opengl.cfg` (`gl_vsync 0`, `fps_max 300`, `gl_check_errors 0`, `gl_vbo 1`, `ex_interp 0.01`, `m_rawinput 1`, `m_filter 0`, `room_off 1`) + toggleable **Low-PC Ultra FPS Mode**.
- **🎮 2-Tab In-Game Quick Command Menu (`H` / `INS`)**
  - **Tab 1 (`BOTS & MATCH`):** Full ZBot controls (`+1 T/CT`, `+4`, `5v5`, `Kick`, `Kill`, `Freeze`, `Knives Only`, Difficulty), match rules, `Unlock Teams (1v10)`, `Low-PC Ultra FPS Mode`, `Live Perf Overlay`, and 1-click map switcher.
  - **Tab 2 (`PRACTICE / BHOP / FUN`):** **Auto-Bhop & Surf (`sv_airaccelerate 100`)**, **Low Gravity (`200`)**, **Noclip**, **God Mode**, **FFA Deathmatch**, **Infinite Ammo/Grenades**, **Clutch Focus Mode**, **MVP Round-Win Sound Kits**, and **0-FPS-Lag Demo Recording**.
- **⚙️ Native C++ Proxy Module (`src/hasar_proxy`)**
  - Custom Win32 DLL proxy (`hasar_proxy.cpp`) extending gameplay & damage feedback.

---

## 📁 Project Structure

```text
CS16_rushVORTEX/
├── docs/images/                 # Promotional banner & feature showcase visuals
├── src/
│   ├── cs16-client/             # Custom Xash3D FWGS CS 1.6 client & mainui_cpp
│   │   ├── cl_dll/              # Tactical HUD, Perf Overlay, Skin Changer & hooks
│   │   └── 3rdparty/mainui_cpp/ # Overhauled vector UI, CommandMenu, SkinChanger, Crosshair
│   ├── hasar_proxy/             # Native C++ Win32 DLL proxy module
│   ├── launcher/                # Modern C# Desktop Launcher UI + Update Checker + Demo Manager
│   └── tools/                   # Python & C++ procedural skin/knife/glove/skybox/audio generators
```

---

## 🛠️ Building From Source

```bash
cd src/cs16-client
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_SERVER=OFF -DBUILD_EXTRAS=OFF -DBUILD_MAINUI=ON -DBUILD_CLIENT=ON -S . -B build
cmake --build build --target menu client
```

---

## 👤 Author

**[@rushVORTEX0](https://github.com/rushVORTEX0)** — Software Developer from Türkiye 🇹🇷
