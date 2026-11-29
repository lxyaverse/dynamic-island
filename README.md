<div align="center">

# 🏝️ Dynamic Island for Windows — Standalone

**The iPhone-style Dynamic Island, living at the top of your Windows desktop.**
**One `.exe`. No Windhawk. No installer.**

![Windows 10/11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?logo=windows&logoColor=white)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Direct2D](https://img.shields.io/badge/Rendering-Direct2D-8A2BE2)
![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)

![Dynamic Island running on the desktop](https://raw.githubusercontent.com/devcode90/Dynamic-Island-for-Windows/793cf954d51aa9748c39d544187fab6e25ecd0fb/previews/desktop.png)

</div>

---

## Why this exists

[Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows) is a gorgeous [Windhawk](https://windhawk.net) mod. This repo turns it into a **standalone app**: the same island, the same features, but it runs on its own as `DynamicIsland.exe`, configured by a plain `settings.ini` that reloads live the moment you save it.

- ⚡ **No mod manager needed.** Double-click and it's there.
- 📝 **Settings in a text file.** Edit `settings.ini`, hit save, watch it change.
- 🔒 **Privacy switches up front.** Every module that hooks input or talks to the network can be turned off in one place.
- 🔁 **Tracks upstream.** The original mod source is converted automatically at build time, so new upstream versions drop straight in.

---

## ✨ What it does

Hover to expand, scroll to switch views. The island reacts to what's happening on your PC.

| | Module | What you get |
| :---: | :--- | :--- |
| 🎵 | **Media** | Album art, track info, live waveform, playback controls, and the current **synced lyric line** |
| 🎤 | **Lyrics page** | Scroll or swipe to a full lyrics view: 5 synced lines, with the one being sung highlighted |
| 📅 | **Calendar** | A clean monthly grid with today in your accent colour |
| 🌤️ | **Weather** | Temperature, feels-like, wind and humidity |
| 🖥️ | **Hardware monitor** | CPU, RAM, GPU, disk and network, turning amber at 75% and red at 90% |
| 🎮 | **Game overlay** | FPS, CPU, GPU, RAM and disk while you play |
| 🎙️ | **Privacy dots** | Orange dot while your mic is in use, green while your camera is |
| 📋 | **Clipboard** | A quick preview of what you just copied, including images |
| 🔋 | **Battery & Bluetooth** | Battery state, plus battery levels for connected Bluetooth devices |
| 🔊 | **Volume, Caps Lock, Num Lock** | Shown right on the island as they change |
| ⏱️ | **Timer & progress** | A focus timer and download/progress tracking |
| 📁 | **File tray** | Drop files on the island to park them, then click to open |

<div align="center">

![Dynamic Island surfaces](https://raw.githubusercontent.com/devcode90/Dynamic-Island-for-Windows/793cf954d51aa9748c39d544187fab6e25ecd0fb/previews/Full-preview-v2.png)

</div>

### 🎤 Sing along

Play a song and the expanded media view shows the current lyric line above the progress bar, timed to the music. Scroll or swipe to the **lyrics page** for five lines at once, with the current line highlighted as the song moves. Lyrics come from [lrclib.net](https://lrclib.net). Turn them on or off with `Lyrics=` and `LyricsPage=` in `settings.ini`.

### 🎨 Make it yours

- **8 themes:** Obsidian, Graphite, Slate, Nord, Evergreen, Espresso, Plum, Porcelain, or your own hex colours (alpha supported)
- **3 shapes:** pill, notch, or Windows 11 style
- **Real blur or acrylic** behind the island
- **Silky animations** up to 360 Hz+, in Smooth, Default, Bouncy or Snappy styles
- **Any corner, any monitor**, or follow your mouse between screens
- **12 languages**, 12/24-hour clock, custom date formats
- **Ctrl+Alt+D** hides it completely; CPU drops to ~0% while hidden

---

## 🚀 Getting started

### Build it

You need **Visual Studio 2022** with the *Desktop development with C++* workload.

1. Open **x64 Native Tools Command Prompt for VS 2022**.
2. Go to this folder and run:

   ```bat
   build.bat
   ```

3. You get `DynamicIsland.exe`. Keep `settings.ini` next to it.

### Run it

Double-click `DynamicIsland.exe`. To start it with Windows, put a shortcut to it in `shell:startup`.

- **Right-click** the island for themes, shape, transparency, pin-open and **Exit**
- **Hover** to expand, **scroll** to switch views
- **Ctrl+Alt+D** to hide/show

---

## ⚙️ Settings

Everything lives in [`settings.ini`](settings.ini), commented section by section: Appearance, Behavior, Animations, Themes, Indicators, Modules and Shortcuts. Save the file and the island updates instantly, with no restart.

### 🔒 Privacy profile

Want zero input hooks and zero network traffic? Set these:

```ini
[Modules]
CapsLock=0      ; no keyboard hook is ever installed
Clipboard=0     ; clipboard is never read
Weather=0       ; no requests to wttr.in
Lyrics=0        ; no requests to lrclib.net

[Behavior]
UnhideOnHover=0 ; no mouse hook is ever installed
```

Tip: with weather on, set `WeatherCity=` to your city so the location isn't guessed from your IP.

> **Notifications** need Windows' permission: *Settings → Privacy & security → Notifications → Let apps access your notifications*.

---

## 🛠️ How the standalone build works

```
dynamic_island.cpp ──port.ps1──▶ dynamic_island_standalone.cpp ─┐
   (original mod)                                                ├─ cl.exe ─▶ DynamicIsland.exe
windhawk_shim.h + main.cpp ──────────────────────────────────────┘
```

| File | Role |
| :--- | :--- |
| `dynamic_island.cpp` | The original Windhawk mod source, kept as-is |
| `port.ps1` | Strips the Windhawk launcher, wires in the shim, and adds *Exit* to the menu |
| `windhawk_shim.h` | Stands in for Windhawk's APIs: settings come from `settings.ini`, state goes to `state.ini` |
| `main.cpp` | Entry point: per-monitor DPI, single instance, live reload of `settings.ini` |
| `build.bat` | Runs the port, then compiles everything |

**Updating to a new upstream version:** replace `dynamic_island.cpp` with the new mod source and run `build.bat` again.

---

## 🙏 Credits

All island features are the work of **[Himanshu (devcode90)](https://github.com/devcode90)** and the contributors to [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows): [Sarthak Singh](https://github.com/sarthakaksh), [ciizerr](https://github.com/ciizerr), [ChrisSch-dev](https://github.com/ChrisSch-dev) and [thevioletto](https://github.com/thevioletto). Preview images are from the upstream repo. This repo adds the standalone wrapper.

For bugs in the island itself, see the [upstream issues](https://github.com/devcode90/dynamic-island-for-windows/issues). For problems with the standalone build, [open an issue here](https://github.com/lxyaverse/dynamic-island/issues).

## 📄 License

[MIT](LICENSE), the same as the original mod.

<div align="center">

⭐ **If it makes your desktop nicer, star the repo!** ⭐

</div>
