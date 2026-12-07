### `~'Cause you're a natural; A beating heart of stone`

| Worick B. — Diagnostics for PC & Notebook |
| :--- |
| A lightweight, single-executable hardware inspection utility for Windows desktops and laptops (including WinPE / Safe Mode environments), engineered for instant startup, real-time monitoring, and clean `.TXT` / clipboard reporting. |

## ✨ Key Features

| Feature | Details |
| :--- | :--- |
| **Real-Time Summary** | • **CPU & System:** Processor model, clock speed (`MHz`), logical cores, real-time CPU load bar, hostname, and system uptime.<br>• **GPU:** Dedicated/integrated graphics adapter name, VRAM capacity (`MB`), and live 3D engine utilization (`%`).<br>• **Memory (RAM):** Available vs. total physical memory (`GB`) and live usage indicator.<br>• **Battery Health:** Real charge percentage, charging/discharging state, design vs. full-charged capacity (`mWh`), and calculated wear level (`%`) — with automatic desktop detection. |
| **Motherboard & UEFI Firmware** | Direct SMBIOS hardware table inspection for motherboard manufacturer, model, serial number, BIOS vendor, version, and build date. |
| **Storage & Physical Health** | Drive capacity breakdown (`GB` free / total) across mounted volumes and physical **S.M.A.R.T.** health status check for Disk 0. |
| **Thermal & Sensor Monitoring** | ACPI / WMI thermal zone temperature readout (`°C`) with live thermal load bar and status diagnostics. |
| **One-Click Reporting & Adaptive UI** | • Copy complete hardware specs to the clipboard (**`Copy Summary`**) or export a formatted report (**`Export .TXT`**).<br>• Automatic window height adaptation per tab, dynamic load-colored progress bars, and 5 built-in themes. |
| **WinPE & Safe Mode Ready** | Uses **[ShawarmaUI](https://github.com/worick-b/ShawarmaUI)** dynamic Direct2D/ClearType backend with automatic Win32 GDI fallback, running cleanly even without GPU drivers installed. |
| **It's** | `A personal project, don't expect a dev master blaster (12" Version)`. |

## 🚀 Building (MinGW-w64 / GCC C++17)

| Step | Details |
| :--- | :--- |
| **Instructions** | Place `ShawarmaUI.h`, `hardware.h`, `main.cpp`, and `resource.o` in the project directory, then compile into a standalone executable: |
| **Command** | `g++ -Os -pipe -msse4.2 -fno-math-errno -fno-trapping-math -fno-rtti -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-attributes -Wno-cast-function-type -Wno-ignored-qualifiers -s -std=c++17 main.cpp resource.o -o "Diagnostic Avancado.exe" -Wl,--gc-sections -lpdh -ldxgi -lwbemuuid -lsetupapi -lole32 -loleaut32 -luuid -lgdi32 -lmsimg32 -ldwmapi -lcomdlg32 -ladvapi32 -lshell32 -mwindows -static` |
