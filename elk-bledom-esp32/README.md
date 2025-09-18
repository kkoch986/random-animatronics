# UFO Halloween Prop Controller

A DMX-controlled ESP32-C3 system for controlling my UFO Halloween prop.
Controls Bluetooth LED strips (the ELK_BLEDOM variety),
a set of RGB LEDs (i built mine into an old broken DMX par light and used the LEDs which still worked),
2 relays (i use one to control fog and another for controlling the RGB LED fans placed inside),

## UFO Effect Programming

| DMX Channel Offset | UFO Function | Value Range | Halloween Effect |
|---------|--------------|-------------|------------------|
| 0 | BLE LED Mode | 0-28 | Pattern for the ELK_BLEDOM leds (see values below) |
| | | 64 | Custom color mode (uses ch 2,3,4 and 5) |
| 1 | Effect Speed | 0-255 | Used to control some  of the effects speed (flashing speed etc...) |
| 2 | Red Intensity | 0-255 | Red component (custom mode) |
| 3 | Green Intensity | 0-255 | Green component (custom mode) |
| 4 | Blue Intensity | 0-255 | Blue component (custom mode) |
| 5 | Master Brightness | 0-255 | Overall LED brightness |
| 6 | Fog Machine | 0-126 / 127-255 | Off / On relay 1 |
| 7 | Fans | 0-126 / 127-255 | Off / On relay 2 |
| 8 | External LED Red | 0-255 | Ground effect red |
| 9 | External LED Green | 0-255 | Ground effect green |
| 10 | External LED Blue | 0-255 | Ground effect blue |

**Note**: DMX channels start at offset 112 (configurable in config.h)

## UFO Animation Patterns

| Mode | UFO Effect |
|------|------------|
| 0-6 | Static Colors, not all that practically useful since you can juse use custom color mode |
| 7 | Three Color Jump |
| 8 | Seven Color Jump |
| 9 | Three Color Fade |
| 10 | Seven Color Fade |
| 11-17 | Single Color Gradual |
| 18-20 | Two Color Fade |
| 21 | Seven Color Strobe |
| 22-28 | Single Color Strobe |

## Setup

### Prerequisites

- [PlatformIO](https://platformio.org/) installed
- ESP32-C3 development board

### Building and Deploying

1. Clone this repository:

```bash
git clone <repository-url>
cd ufo-controller
```

2. Set up WiFi credentials:

```bash
cp src/secrets.h.example src/secrets.h
# Edit src/secrets.h with your actual WiFi credentials
```

3. Build and deploy to your UFO prop:

```bash
make dev
```

Or use individual commands:

```bash
make build    # Build the project
make upload   # Upload to ESP32-C3
make monitor  # Monitor UFO controller status
```

## UFO Prop Configuration

Key settings for your Halloween UFO in `src/config.h`:

```cpp
#define DEVICE_HOSTNAME "ufo"        // Network name for your UFO
#define DMX_OFFSET 112               // DMX starting channel for Halloween show
#define RELAY_1_PIN 2                // Fog machine control
#define RELAY_2_PIN 3                // Sound effects trigger
#define EXT_LED_R_PIN 5              // Landing beacon red
#define EXT_LED_G_PIN 6              // Landing beacon green  
#define EXT_LED_B_PIN 7              // Landing beacon blue
```

## Remote UFO Control

Connect via Telnet to monitor and test your UFO effects:

```bash
telnet ufo.local 23
```

### Telnet Commands

Perfect for Halloween setup and testing:

#### System Commands

- `help` - Show all available commands
- `restart` - Restart the ESP32 controller
- `status` - Show BLE connection status to LED strips

#### UFO Lighting Control

- `power <on|off>` - Turn UFO lights on/off
- `color <r> <g> <b>` - Set custom RGB color (0-255)
- `brightness <0-255>` - Set overall brightness
- `speed <0-255>` - Set animation speed
- `pattern <name>` - Set UFO effect pattern (see patterns below)

#### DMX Monitoring

- `dmx` - Show current DMX values for all UFO channels
- `dmxall` - Display all 512 DMX channels in hex format

#### Available Patterns

Use `pattern <name>` with these UFO effects:

**Static Colors**: `red`, `blue`, `green`, `cyan`, `yellow`, `purple`, `white`

**Jumping Effects**: `3jump`, `7jump` (classic UFO tri-color and rainbow flashing)

**Fading Effects**: `3fade`, `7fade` (smooth color transitions)

**Gradual Effects**: `red_gradual`, `green_gradual`, `blue_gradual`, `yellow_gradual`, `cyan_gradual`, `purple_gradual`, `white_gradual`

**Cross Fades**: `red_green_fade`, `red_blue_fade`, `green_blue_fade`

**Strobe Effects**: `7strobe`, `red_strobe`, `green_strobe`, `blue_strobe`, `yellow_strobe`, `cyan_strobe`, `purple_strobe`, `white_strobe`

## Development

### Project Structure

```
src/
├── main.cpp              # Main application entry point
├── config.h              # Hardware and network configuration
├── ble_controller.*      # BLE communication with LED strips
├── dmx.*                 # DMX512 input processing
├── relay_controller.*    # Relay output control
├── telnet.*              # Telnet debugging interface
└── wifi_manager.*        # WiFi connection management
```

### Make Targets

| Target | Description |
|--------|-------------|
| `make build` | Compile the project |
| `make upload` | Flash firmware to device |
| `make monitor` | Start serial monitor |
| `make dev` | Build, upload, and monitor |
| `make clean` | Clean build files |
| `make deps` | Install dependencies |
| `make format` | Format source code |
| `make help` | Show all available targets |

### Debug Mode

Enable debug output by uncommenting in `platformio.ini`:

```ini
build_flags =
  -DENABLE_DEBUG
```

## Schematic

See `schematic.pdf` for hardware connections and wiring diagrams.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
