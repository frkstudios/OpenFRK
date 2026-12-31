# OpenFRK

OpenFRK is a lightweight, command-line utility for Windows that provides icon extraction, GodMode shortcut generation, low-level input and network monitoring, process analysis, and system information tools.

## Features

- Extract all embedded icons from any given executable or DLL.
- Batch extract icons from all DLLs within the `System32` directory.
- Convert extracted PNG icons into Base64-encoded HTML image tags.
- Launch Windows applications or custom executables directly via the command line.
- Single-file executable with embedded resources (icon, PowerShell scripts, and project info).
- Generate "GodMode" shortcuts (system CLSIDs, MS-Settings, URL Protocols) with detailed CSV statistics.
- Low-level keyboard listener (`WH_KEYBOARD_LL`).
- Low-level mouse listener (`WH_MOUSE_LL`).
- Network listener (ETW real-time trace + 100 ms polling for TCP, UDP, and network adapters).
- Matrix stream (green console output).
- System kernel info (`Windows NT` version, build, architecture, product name).
- Process and file data collector (file info, version info, SHA-256 hash, process details, loaded modules, network connections).
- MSI installer with GPL-3.0 license agreement, 18+ age confirmation, and customizable installation path.

## Prerequisites

- Windows 10 or Windows 11 (x64).
- MinGW-w64 (w64devkit) for compilation.
- PowerShell (included by default in Windows).
- WiX Toolset v7 (for MSI build).

## Usage

- `openfrk run --app <exe_path>`
- `openfrk run --godmode <Output_Directory>`
- `openfrk run --keyboardlistener`
- `openfrk run --mouselistener [--log <file>]`
- `openfrk run --networklistener [--log <file>]`
- `openfrk run --matrix`
- `openfrk run --"uname -a"`
- `openfrk get --icos <Output_Directory>`
- `openfrk get --appicon <Output_Dir> <exe_name> [--htmllang <txt_path>]`
- `openfrk get --dataofinfoandproccess <app_or_program_path>`
- `openfrk whatisopenfrk`

## Listener Notes

- Press `Ctrl+,` to stop the active listener.
- `Ctrl+C` is supported as a fallback.
- Network listener outputs to the console and, when `--log <file>` is provided, writes the same output to the specified file.

## GodMode Feature

Extracts system shortcuts (CLSIDs, MS-Settings, URL Protocols), creates a dedicated folder, and saves detailed CSV statistics.

## Installer

The MSI installer includes:

- GPL-3.0 license agreement (`License.rtf`)
- 18+ age confirmation dialog
- Customizable installation directory (default: `Program Files\OpenFRK`)

## License

GPL-3.0 — see [LICENSE](LICENSE).

Copyright (c) 2023-Present FRK Studios.