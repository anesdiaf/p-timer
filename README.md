# p-timer

![p-timer app screenshot](images/screenshot.png)

p-timer is a small desktop timer app written in C with the [CUI](https://github.com/yappologistic/CUI) library.
It has a Pomodoro timer, a stopwatch, a countdown timer, a task list, posture checks, and water reminders.

## Features

- **Pomodoro:** focus, short break, and long break phases. You can set each phase length, turn on auto next, and see a progress ring and the completed session count.
- **Stopwatch:** start, pause, reset, and laps. It keeps up to 50 laps.
- **Timer:** presets of 1, 5, 10, 15, 30, and 60 minutes, plus a custom time from 1 to 120 minutes.
- **Tasks:** one current task at a time. Finished tasks go to a history list with the start time, finish time, session count, and focus minutes.
- **Posture checks:** a reminder every N minutes. You can choose Done or Snooze 5 min.
- **Water reminder:** a reminder every N minutes with a daily glass goal and counter.
- **Alarms:** loud sounds for finished timers, posture checks, and water reminders. One alarm plays at a time. A higher priority alarm interrupts a lower one. You can set how long a repeating alarm plays.
- **Settings:** dark and light theme, timer lengths, alarm length, and reminder settings. The settings save automatically.
- **Window:** a borderless window with a custom title bar, logo, minimize, close, and resize borders.
- **Tray (Windows):** the button left of minimize hides the window to the system tray. The app keeps running in the background. Use the tray icon to show the window, stop an alarm, or exit.

## Project files

| File | Purpose |
| --- | --- |
| `src/` | App source code, split by function (see below). |
| `CMakeLists.txt` | Build file. It fetches CUI v1.5.0 and copies `assets/` beside the exe. |
| `app.rc` | Windows icon resource for the exe. |
| `assets/alarm.mp3` | Sound for Pomodoro and Timer alarms. |
| `assets/hydrate.mp3` | Sound for the water reminder. |
| `assets/posture.mp3` | Sound for the posture check. |
| `assets/icon.ico` | App and tray icon. |
| `assets/logo.png` | Logo shown in the title bar. |

## Source layout

| File | Purpose |
| --- | --- |
| `src/app.h` | Shared types, constants, and module interfaces. |
| `src/main.c` | App startup and main loop. |
| `src/app.c` | Timer and reminder logic, daily counters, shared tables. |
| `src/alarm.c` | Sound alarm controller. |
| `src/settings.c` | Load and save `settings.txt`. |
| `src/tasks.c` | Current task and `tasks-history.json`. |
| `src/paths.c` | Paths beside the executable and in `assets/`. |
| `src/platform_win32.c` | Windows window, tray, icon, and sound code. |
| `src/platform_x11.c` | Linux/X11 window and sound code. |
| `src/platform_stub.c` | Fallback for other systems. |
| `src/ui.c` | Window frame, title bar, header, and alarm banner. |
| `src/ui_timers.c` | Pomodoro, stopwatch, and timer cards. |
| `src/ui_health.c` | Posture and water cards. |
| `src/ui_tasks.c` | Tasks tab. |
| `src/ui_settings.c` | Settings tab. |

The app saves two files beside the executable:

- `settings.txt`: settings, the current task, and daily counters.
- `tasks-history.json`: finished tasks. Each record has `title`, `created_at`, `finished_at`, `sessions`, and `focus_seconds`.

## Build

You need CMake and a C compiler. CMake downloads CUI on the first build.

Windows (MSVC):

```sh
cmake -S . -B build
cmake --build build --config Release
```

The app is `build/Release/p_timer.exe`.

Linux:

```sh
cmake -S . -B build
cmake --build build
```

Linux needs the X11 development files. Sound on Linux uses one of these players: `mpv`, `ffplay`, `mpg123`, or `cvlc`.

## Run

```sh
./build/Release/p_timer.exe
```

Keep the `assets` folder beside the exe. The build copies it there for you.

## Notes

- The Windows tray is tested on Windows only. On Linux, the tray button minimizes the window.
- The Linux code is not tested yet.
- No external libraries are needed beyond CUI and the system libraries.
