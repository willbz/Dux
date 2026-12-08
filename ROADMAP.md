## Alpha Feature Checklist

**Legend:** ✅ Implemented · ⬜ Not yet implemented

### Basic Commands and Timing

| Feature                | Status | Description                      |
|------------------------|--------|----------------------------------|
| `REM`                  | ✅     | Comments                         |
| `STRING`               | ✅     | Text input                       |
| `DELAY`                | ✅     | Execution delay                  |
| `STRINGLN`             | ⬜     | `STRING` followed by Enter       |
| `DEFAULT_DELAY`        | ⬜     | Default delay between commands   |
| `DEFAULT_STRING_DELAY` | ⬜     | Default delay between characters |
| `STRING_DELAY`         | ⬜     | Per-character delay              |

### Variables and Expressions

| Feature               | Status |
|-----------------------|--------|
| Variable declarations | ⬜     |
| Variable assignment   | ⬜     |
| Variable references   | ⬜     |
| Arithmetic operators  | ⬜     |
| Comparison operators  | ⬜     |
| Logical operators     | ⬜     |

### Control Flow

| Feature     | Status |
|-------------|--------|
| `IF`        | ⬜     |
| `ELSE`      | ⬜     |
| `END_IF`    | ⬜     |
| `WHILE`     | ⬜     |
| `END_WHILE` | ⬜     |


## Longer-Term Roadmap

### Functions and Advanced Language Features

| Feature               | Status | Description                 |
|-----------------------|--------|-----------------------------|
| Function declarations | ⬜     |                             |
| Function calls        | ⬜     |                             |
| Function parameters   | ⬜     | Proposed capability         |
| Return values         | ⬜     |                             |
| String operations     | ⬜     | Scope TBD                   |
| Extensions            | ⬜     | Model TBD                   |
| Randomization         | ⬜     |                             |
| Jitter                | ⬜     |                             |
| `REPEAT`              | ⬜     | Repeat the previous command |

### Keyboard Input

| Feature     | Status | Description                |
|-------------|--------|----------------------------|
| `HOLD`      | ⬜     |                            |
| `RELEASE`   | ⬜     |                            |
| `ALTSTRING` | ⬜     | ALT+Numpad text input      |
| `ALTCHAR`   | ⬜     | ALT+Numpad character input |
| `MEDIA`     | ⬜     |                            |

### Mouse Input

| Feature       | Status | Description |
|---------------|--------|-------------|
| `LEFTCLICK`   | ⬜     |             |
| `RIGHTCLICK`  | ⬜     |             |
| `MOUSEMOVE`   | ⬜     |             |
| `MOUSESCROLL` | ⬜     |             |

### Device Integration and Hardware Capabilities

| Feature                   | Status | Description                         |
|---------------------------|--------|-------------------------------------|
| USB HID integration       | ⬜     | Connect script actions to USB input |
| `WAIT_FOR_BUTTON_PRESS`   | ⬜     |                                     |
| `ID`                      | ⬜     | USB device id                       |
| `BLE_ID`                  | ⬜     | Bluetooth device id                 |
| USB storage functionality | ⬜     |                                     |
| OS detection              | ⬜     |                                     |
| Keystroke reflection      | ⬜     |                                     |

### Extra

| Feature | Status | Notes                                  |
|---------|--------|----------------------------------------|
| `SYSRQ` | ⬜     | BadKB-specific compatibility candidate |