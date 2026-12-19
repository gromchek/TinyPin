# TinyPin

A tiny Windows utility that keeps selected windows always on top and highlights them with a blue border. It lives in the system tray and uses a global hotkey — no installer, no background services, just a single small executable.

## Features

- Pin any window on top of all others with a single hotkey.
- Pinned windows are outlined with a 4 px blue border so you can tell at a glance which windows are pinned.
- Pin multiple windows at once; each gets its own border.
- Press the hotkey on an already-pinned window to unpin it.
- "Unpin all" option in the tray menu.
- Per-monitor DPI aware — works correctly across multiple monitors with different scaling.
- Configurable hotkey via a plain-text `.ini` file.
- Tray menu with "Unpin all", "Open config", and "Exit".

## How to use

1. Run `TinyPin.exe`. An icon appears in the system tray.
2. Focus the window you want to keep on top.
3. Press **`Ctrl + Win + T`**.
   - The window is pinned on top and gets a blue border.
4. Press **`Ctrl + Win + T`** again while that window is focused to unpin it.
5. Repeat for any number of windows.

Right-click the tray icon to:
- **Unpin all** — removes the pin and border from every window.
- **Open config** — opens `TinyPin.ini` in your default text editor.
- **Exit** — quits TinyPin (also unpins everything).

## Configuration

`TinyPin.ini` sits next to `TinyPin.exe` and is created automatically on first run with default values:

```ini
[Hotkey]
Modifiers=Ctrl+Win
Key=T
```

- **`Modifiers`** — any combination of `Ctrl`, `Alt`, `Shift`, `Win`, joined with `+`.
- **`Key`** — a single letter/digit (`A`–`Z`, `0`–`9`), a function key (`F1`–`F24`), or a named key: `Space`, `Tab`, `Enter`, `Esc`, `Backspace`, `Delete`, `Insert`, `Home`, `End`, `PageUp`, `PageDown`, `Left`, `Right`, `Up`, `Down`, `Pause`, `PrintScreen`, `CapsLock`, `NumLock`, `ScrollLock`.

Restart TinyPin after editing the config. Invalid or missing values fall back to defaults.

## Building

Requirements:
- Windows 7 or newer
- CMake 3.16+
- A C++17 compiler: MSVC (Visual Studio 2017+) or MinGW-w64

From a terminal in the project directory:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The result is `TinyPin.exe` (in `build/Release/` for MSVC, `build/` for MinGW). Place it anywhere you like — `TinyPin.ini` will be created next to it on first launch.

> If you use MinGW, make sure `g++`, `cmake`, and `mingw32-make` (or `ninja`) are available on your `PATH`. For MSVC, run the commands from "x64 Native Tools Command Prompt for VS".

## License

Do whatever you want with it.
