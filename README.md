> *Ultra-lightweight, native Windows hardware diagnostics & telemetry tool — built in modern C++17 with Direct2D/GDI hybrid rendering and ShawarmaUI.*

#### **Worick B. — Advanced Diagnostics for PC & Notebook** is a portable, single-executable hardware inspection and system telemetry utility for Windows desktops and laptops (including WinPE / Safe Mode environments), engineered for instant startup, real-time monitoring, and clean `.TXT` / clipboard reporting.
---

## ✨ Key Features
- **Real-Time Telemetry (`Summary`):** 
- **CPU & System:** Processor model, clock speed (`MHz`), logical cores, real-time CPU load bar, hostname, and system uptime. 
- **GPU:** Dedicated/integrated graphics adapter name, VRAM capacity (`MB`), and live 3D engine utilization (`%`). 
- **Memory (RAM):** Available vs. total physical memory (`GB`) and live usage indicator. 
- **Battery Health:** Real charge percentage, charging/discharging state, design vs. full-charged capacity (`mWh`), and calculated wear level (`%`) — with automatic desktop detection.
- **Motherboard & UEFI Firmware (`Board & BIOS`):** Direct SMBIOS hardware table inspection for motherboard manufacturer, model, serial number, BIOS vendor, version, and build date.
- **Storage & Physical Health (`Disks`):** Drive capacity breakdown (`GB` free / total) across mounted volumes and physical **S.M.A.R.T.** health status check for Disk 0.
- **Thermal & Sensor Monitoring (`Sensors`):** ACPI / WMI thermal zone temperature readout (`°C`) with live thermal load bar and status diagnostics.
- **One-Click Reporting & Adaptive UI:** 
- Copy complete hardware specs to the clipboard (**`Copy Summary`**) or export a formatted report (**`Export .TXT`**). 
- Automatic window height adaptation (`AutoResizeWindowHeight`) per tab, dynamic load-colored progress bars, and 5 built-in themes (`Teal Gold`, `Neon Red`, `Cyber ​​Purple`, `Rose Gold`, `Light Clean`) persisted in the Windows Registry.
- **WinPE & Safe Mode Ready:** Uses **ShawarmaUI's** dynamic Direct2D/ClearType backend with automatic Win32 GDI fallback, running cleanly even without GPU drivers installed.
- **It's:** `A personal project, don't expect a dev master blaster (12" Version)`.
---

## 🚀 Building (MinGW-w64 / GCC C++17)
Place `ShawarmaUI.h`, `hardware.h`, `main.cpp`, and `resource.o` in the project directory, then compile into a standalone executable:

```bash
g++ -Os -pipe -msse4.2 -fno-math-errno -fno-trapping-math -fno-rtti -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-attributes -Wno-cast-function-type -Wno-ignored-qualifiers -s -std=c++17 main.cpp resource.o -o "Diagnostic Avancado.exe" -Wl,--gc-sections -lpdh -ldxgi -lwbemuuid -lsetupapi -lole32 -loleaut32 -luuid -lgdi32 -lmsimg32 -ldwmapi -lcomdlg32 -ladvapi32 -lshell32 -mwindows -static
```
---

## 🛠️ Tech Stack
* **Language:** Modern C++17 (`std::filesystem`, `std::array`, `std::vector` — zero C-style arrays)
* **Windows Hardware APIs:** SMBIOS (`GetSystemFirmwareTable`), PDH Performance Counters, DXGI, WMI/ACPI, S.M.A.R.T. IOCTL, and Power Status APIs
* **Graphics & UI:** [ShawarmaUI](https://github.com/worick-b/ShawarmaUI) (Single-header C++17 GUI library with ClearType Direct2D + Win32 GDI fallback)
