# Dux

An open-source interpreter for a scripting language derived from DuckyScript 3.0, designed for integration into other
applications and devices.

> [!IMPORTANT]
> Dux is in early development, working toward an initial alpha.
> Only a small subset of commands is currently implemented
> <br>
> Full DuckyScript 3.0 compatibility is not claimed.

## Project Scope

Dux is an interpreter, not a complete device application or firmware replacement.

This project originally targeted the Flipper Zero, but its scope has grown beyond the device. The Flipper Zero is a
potential future integration target.

# Feature Checklist

**Legend:** ✅ Implemented · 🚧 In progress · ⬜ Not yet implemented

| Feature                | Status | Description                      |
|------------------------|--------|----------------------------------|
| `REM`                  | ✅     | Comments                         |
| `STRING`               | ✅     | Text input                       |
| `DELAY`                | ✅     | Execution delay                  |
| `STRINGLN`             | ⬜     | `STRING` followed by Enter       |
| `DEFAULT_DELAY`        | ⬜     | Default delay between commands   |
| `DEFAULT_STRING_DELAY` | ⬜     | Default delay between characters |
| `STRING_DELAY`         | ⬜     | Per-character delay              |

See the [roadmap](ROADMAP.md) for the full feature checklist and planned improvements.