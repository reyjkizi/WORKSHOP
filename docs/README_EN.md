<div align="center">

# WORKSHOP
**Electronics repair shop · C++17 console management game**

Five shifts. Eight repair orders. One small business to keep afloat.

[![Release](https://img.shields.io/badge/version-1.1.0-2ea44f)](https://github.com/reyjkizi/WORKSHOP/releases)
[![Build and test](https://github.com/reyjkizi/WORKSHOP/actions/workflows/ci.yml/badge.svg)](https://github.com/reyjkizi/WORKSHOP/actions/workflows/ci.yml)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](#build-and-run)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C?logo=cmake&logoColor=white)](#build-and-run)
[![Languages](https://img.shields.io/badge/Language-EN%20%7C%20RU-687386)](#language)

[![Download game](https://img.shields.io/badge/Download-Windows%20x64-2ea44f?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/reyjkizi/WORKSHOP/releases/download/v1.1.0/WORKSHOP-Windows-x64.zip)

[Gameplay](#gameplay) · [Build](#build-and-run) · [Architecture](#architecture) · [Testing](#testing) · [Русская версия](../README.md)

</div>

![Repair desk, captured console output](repair-desk-en.png)

*Preview rendered from actual terminal output.*

## Gameplay

Run an electronics workshop over five working days. Customers bring broken devices, each with a deadline and a repair recipe. Decide which jobs to take on, buy the required parts and manage the time remaining in each shift.

**The goal:** finish at least 6 of 8 orders with 2,500 credits or more. You start with 900 credits, a small stock of parts and five working hours per day.

| System | How it works |
| --- | --- |
| Repair desk | Inspect incoming orders, deadlines, required parts and estimated margins. |
| Inventory & economy | Purchase parts, preview the total price and track available stock. |
| Time & deadlines | Each repair takes time. Unfinished orders expire when their deadline passes. |
| Progress | Save and load a workweek, or restart without closing the application. |
| Language | Switch between English and Russian at any time. Your preference is saved separately. |

The game is deterministic: a failed repair never consumes resources, and a completed order cannot pay twice. The challenge is planning, not random failure.

<details>
<summary>See the final result of a perfect week</summary>

![Successful week, captured console output](week-result.png)

[Full recorded playthrough](demo.txt)

</details>

### Language

Select **8. Language / Язык** in the main menu. All regular menus, parts, order descriptions and results can be displayed in English or Russian. Language settings do not change the underlying part identifiers or saved game format.

![Russian repair desk, captured console output](repair-desk-ru.png)

## Build and run

**Ready-to-play Windows build:** [download the ZIP](https://github.com/reyjkizi/WORKSHOP/releases/download/v1.1.0/WORKSHOP-Windows-x64.zip), extract it, and run `workshop.exe`. Visual Studio is not required.

Requirements: a C++17 compiler and CMake 3.20 or newer. No third-party runtime dependencies.

### Windows · Visual Studio 2022

Install the **Desktop development with C++** workload (including CMake tools). Open the folder containing `CMakeLists.txt` in Visual Studio, select `workshop.exe` and run it with Ctrl+F5.

Or from a terminal:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\workshop.exe
```

For Visual Studio 2026, use the generator `Visual Studio 18 2026` instead.

### Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/workshop
```

The game creates `workshop.save` when you select Save and `workshop.lang` when you choose a language. Both files live in the current working directory and are excluded from Git.

## Architecture

```text
Console UI ──────────► Workshop (game state)
   │                       ├──► Inventory ──► Item
   │                       ├──► Orders & recipes
   └──► Localization      └──► Save / load

                 Tests ──► Workshop and Console UI
```

| File | Responsibility |
| --- | --- |
| `src/WorkshopLearning.cpp` | Console menus, input, action feedback |
| `src/Localization.h/.cpp` | English/Russian text and persisted preference |
| `src/Workshop.h/.cpp` | Purchases, repairs, time, outcomes |
| `src/Inventory.h/.cpp` | Inventory ownership, bounded stock changes |
| `src/Item.h`, `src/Order.h` | Item data, recipes and order states |
| `src/SaveGame.cpp` | Versioned text saves and safe loading |
| `tests/` | Core checks and end-to-end console smoke test |

The project deliberately separates input/output from the domain rules. A GUI could call the same `Workshop` methods without changing how the economy or repair system works.

**Engineering decisions**
- Use classes to hold state and enforce invariants, and structs for simple data.
- Store currency in whole credits rather than floating-point values.
- Validate every requirement before mutating the workshop.
- Parse saves into a temporary game before replacing the active state.
- Keep language selection at the presentation layer so translations cannot break save compatibility.

## Testing

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The core test executable runs **119 checks** for purchases, stock, deadlines, duplicate repair attempts, a complete successful week and persistence. The console test exercises purchase confirmation, actual repair, changing language, save/load, restarting and persisting the language setting across sessions.

A GitHub Actions workflow is included for Ubuntu and Visual Studio 2022. Both CTest suites have passed with Linux/GCC. Both suites also passed locally on Windows using Visual Studio 2026 (MSVC).

## Project scope

WORKSHOP started as a C++ inventory exercise: a struct for item data, a vector for stock, and functions for search and purchase. It grew into a small, complete resource-management game with a defined win condition, persistence, automated tests, and localization.

The project focuses on gameplay state, resource validation and clean separation of rules from presentation. Repairs are single actions with fixed recipes; there is no electrical simulation, procedural content or graphical interface.

**[Technical design](DESIGN.md)** explains the actual decisions and trade-offs, with pointers to the relevant code and regression tests. [Changelog](../CHANGELOG.md) records the difference between the initial MVP and the bilingual release.
