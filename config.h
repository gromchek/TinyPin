#pragma once

#include <windows.h>
#include <string>

// Config file (TinyPin.ini, next to the executable):
//
//   [Hotkey]
//   Modifiers=Ctrl+Win     ; Ctrl, Alt, Shift, Win (any combination, '+' separated)
//   Key=T                  ; A-Z, 0-9, F1-F24, or named: Space, Enter, Esc,
//                          ; Tab, Backspace, Delete, Insert, Home, End,
//                          ; PageUp, PageDown, Left, Right, Up, Down,
//                          ; Pause, PrintScreen, CapsLock, NumLock, ScrollLock
//
// Missing or invalid values fall back to defaults (Ctrl+Win+T).

struct Config
{
	UINT modifiers = MOD_CONTROL | MOD_WIN;
	UINT vk = 'T';
};

// Path to the ini file next to the executable.
std::wstring GetConfigPath();

// Load config from the given ini file. If the file doesn't exist, it's created
// with default values. Missing/invalid fields fall back to defaults.
Config LoadConfig( const std::wstring &path );

// Write the given config to the ini file (creates or overwrites values).
void SaveConfig( const std::wstring &path, const Config &cfg );

// Human-readable formatting (e.g. "Ctrl+Win" and "T") - used for error messages.
std::wstring FormatModifiers( UINT modifiers );
std::wstring FormatKey( UINT vk );
