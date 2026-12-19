# SuperGradhermetic

ESPHome external component for controlling [Gradhermetic SuperGradhermetic blinds](https://gradhermetic.com/en/products/blinds/supergradhermetic) through their ISG-83 interface.

The project combines a reusable C++ component with ESPHome YAML packages for Ethernet-connected ESP32 controllers and Home Assistant integration.

This implementation has been tested with the **SuperGradhermetic SuperNova INT**.

## Features

- Cover entity with open, close, stop, and position control.
- Blind-to-slat and slat-to-blind transitions.
- Configurable motor timings and slat orientation timings per device.
- Local up/down push buttons; pressing both buttons provides stop control.
- Optional door/window detection and tamper inputs.
- Diagnostic text sensors for mode, operation, position, motor position, and target position.
- Configurable default slat orientation from Home Assistant.
- Reset button exposed as a diagnostic ESPHome button.
- Ethernet connectivity using ESP32-P4 Ethernet PHYs or the ESP32-S3 W5500 profile.
- ISR-safe event queues and timer-driven motor control.

## Hardware

This project is intended for an ISG-83 installation with:

- Two relay outputs for the ISG-83 blind commands.
- Optional up and down local button inputs.
- Optional door/window detection and tamper inputs.
- An Ethernet-capable ESP32 controller.

The relay and GPIO assignments are board-specific. Verify the electrical design, relay ratings, motor wiring, and GPIO levels before connecting or powering a device. Shutter motors and relay boards may involve hazardous voltages; installation and testing should be performed by a qualified person.

## System architecture

```mermaid
%%{init: {"flowchart": {"subGraphTitleMargin": {"top": 10, "bottom": 25}}, "themeVariables": {"fontSize": "20px"}}}%%
flowchart LR
    subgraph HAS["<b><span style='font-size:28px'>Home Assistant</span></b>"]
        COVER["<b><span style='font-size:23px'>Cover Entity</span></b><br/>Position + Tilt"]
        DWSE["<b><span style='font-size:23px'>Door/Window Entity</span></b><br/>State + Tamper binary sensors"]
        DIAG["<b><span style='font-size:23px'>Diagnostic Entities</span></b><br/>Text sensors, Reset button"]
    end

    subgraph ESP["<b><span style='font-size:28px'>SGH ESPHome</span></b>"]
        API["<b><span style='font-size:23px'>ESPHome API</span></b>"]
        COMP["<br/><b><span style='font-size:23px'>SuperGradhermetic component</span></b><br/>State machine, Position estimate,<br/>ISR-safe queues, Timers<br/>&nbsp;"]
        API <--> COMP
    end

    SP["<br/>"]
    style SP fill:none,stroke:none

    subgraph IN["<b><span style='font-size:28px'>Optional inputs</span></b>"]
        BTN["<b><span style='font-size:23px'>Blind Buttons</span></b><br/>Up / Down"]
        DWS["<b><span style='font-size:23px'>Door/Window</span></b><br/> State + Tamper contacts"]
    end

    subgraph HAT["<b><span style='font-size:28px'>Relay HAT</span></b>"]
        R1["Relay 1 NO = A"]
        R2["Relay 2 NO = B"]
        COM["COM Relay 1</br/>COM Relay 2"]
    end

    subgraph ISG["<b><span style='font-size:28px'>ISG-83 BUS line</span></b>"]
        P1["Pin 1: Down"]
        P2["Pin 2: Up"]
        P3["Pin 3: Common"]
    end

    COVER <--> API
    DWSE <--> API
    DIAG <--> API
    DIAG ~~~ SP
    BTN -->|"GPIO21 / GPIO22"| COMP
    DWS -->|"GPIO23 / GPIO26"| COMP
    COMP -->|GPIO14| R1
    COMP -->|GPIO6| R2
    R1 -->|contact| P1
    R2 -->|contact| P2
    COM ---|contact| P3
```

- **Home Assistant:** exposes the blind as a cover entity with position and tilt (slat orientation), plus diagnostic entities, through the ESPHome API over Ethernet.
- **Waveshare module:** runs the component, which holds the state machine and position estimate, and drives the relay HAT.
- **Relay HAT:** two relays reproduce the ISG-83 open, close, stop, and slat commands as momentary contact closures. Relay 1 (A) is driven by the relay A GPIO and relay 2 (B) by the relay B GPIO; the relay commons (COM) are tied together.
- **ISG-83:** the Gradhermetic interface that drives the blind motor. Its BUS line uses pins 1 to 3: pin 1 is Down, pin 2 is Up, and pin 3 is Common.
- **Buttons (optional):** local up/down inputs read by the module; both pressed together stop the blind.
- **Door/window sensors (optional):** detect and tamper inputs read by the module and reported to Home Assistant.

The ISG-83 does not report any state back, so the position and tilt shown in Home Assistant are estimated by the module.

## ISG-83 control model

The ISG-83 interface is controlled through two relay outputs. The relays reproduce the blind commands expected by the Gradhermetic controller; this project does not communicate with the ISG-83 through a serial data bus.

The component maintains two related operating modes:

- **Blind mode:** controls the complete blind movement using open, close, and stop commands. Position is estimated from the configured travel durations.
- **Slat orientation mode:** adjusts the slat orientation after the blind has reached the appropriate position. Orientation is estimated from timed motor movements using the configured unit and full orientation durations.

Transitions between these modes are handled by the component state machine. A blind-to-slat transition moves the blind to the required reference position, waits for the configured transition delay, and then drives the orientation command for the required duration. The reverse transition returns from slat orientation to blind travel control. Motor security delays and command timing prevent conflicting relay commands from being applied together.

Because the ISG-83 operation is time-based, `open_duration`, `close_duration`, and the slat transition/orientation durations must be measured and calibrated for each installation. The reported position is a software estimate and should be checked against the physical blind during commissioning.

## Optional buttons protocol

The optional local controls use two active-low GPIO inputs with internal pull-ups:

- **UP:** the blind opens in blind mode. In slat mode, each short press opens the slats by 10%, and a long press returns to full blind opening.
- **DOWN:** the blind closes in blind mode. In slat mode, each short press closes the slats by 10%, and a long press returns to full blind closing.
- **UP + DOWN:** a short press stops blind movement. A long press in blind mode moves the slats to the configured default orientation.

Button inputs are interrupt-driven and debounced by the component before commands are generated. A long press is recognized after approximately 1 second. A very-long press, approximately 5 seconds, requests a cover reset that returns the blind to its fully opened position. Button commands are interpreted according to the current blind or slat mode, so the same physical input can produce a full-travel or slat-orientation command.

## Supported board profiles

| Profile | ESPHome include | Network hardware |
| --- | --- | --- |
| Waveshare ESP32-P4 ETH revision 1 (Old Pre-production) | `confs/bsp_waveshare_esp32-p4-eth_r1.x.yaml` | IP101 Ethernet PHY |
| Waveshare ESP32-P4 ETH revision 3 | `confs/bsp_waveshare_esp32-p4-eth_r3.x.yaml` | IP101 Ethernet PHY |
| Waveshare ESP32-S3 ETH | `confs/bsp_waveshare_esp32-s3-eth.yaml` | W5500 Ethernet controller |

Select the board profile that matches the ESP32 hardware used with the ISG-83 interface.

## Wiring

The table below uses the Waveshare ESP32-P4 ETH revision 3 profile (`confs/bsp_waveshare_esp32-p4-eth_r3.x.yaml`) as an example. Other profiles use different GPIOs; see the matching `confs/bsp_*.yaml` file.

| Function | Substitution | Example GPIO (P4 r3) | Connection |
| --- | --- | --- | --- |
| ISG relay A | `supergradhermetic_isg_relay_a_gpio` | `GPIO14` | Relay 1, active high. Closes ISG-83 pin 1 (Down) to pin 3 (Common) for the **close** command. |
| ISG relay B | `supergradhermetic_isg_relay_b_gpio` | `GPIO6` | Relay 2, active high. Closes ISG-83 pin 2 (Up) to pin 3 (Common) for the **open** command. |
| Button UP | `supergradhermetic_blind_button_up_gpio` | `GPIO21` | Push button between the GPIO and GND (internal pull-up, active low). |
| Button DOWN | `supergradhermetic_blind_button_down_gpio` | `GPIO22` | Push button between the GPIO and GND (internal pull-up, active low). |
| Door/window detect | `supergradhermetic_door_window_sensor_detect_gpio` | `GPIO23` (disabled by default) | Dry contact between the GPIO and GND (internal pull-up). |
| Door/window tamper | `supergradhermetic_door_window_sensor_tamper_gpio` | `GPIO26` (disabled by default) | Dry contact between the GPIO and GND (internal pull-up). |

ISG-83 commands are momentary contact closures generated by the relays:

- **Relay A** pulses for close, **relay B** pulses for open.
- **Relays A + B together** stop the blind with a short pulse, or switch to slat orientation with a long pulse.
- Slat orientation steps and the cover reset use the same relays with different pulse durations.

Wire the relay contacts to the ISG-83 BUS line as follows, and connect the relay HAT to the GPIOs listed in your board profile:

| ISG-83 BUS pin | Function | Relay HAT |
| --- | --- | --- |
| 1 | Down | Relay 1 (A) contact |
| 2 | Up | Relay 2 (B) contact |
| 3 | Common | Common (COM) of relay 1 and relay 2 |

Door/window and tamper inputs are read with the internal pull-up enabled and debounced. An input reading high (contact open) is reported as triggered. To use them, set the two substitutions to the GPIOs wired to your sensor, for example:

```yaml
substitutions:
  supergradhermetic_door_window_sensor_detect_gpio: "GPIO23"
  supergradhermetic_door_window_sensor_tamper_gpio: "GPIO26"
```

The up/down buttons, door/window, and tamper inputs are optional; set their substitutions to `""` to disable them.

## Tested hardware

| Hardware | Role | Result |
| --- | --- | --- |
| [Waveshare ESP32-P4-ETH-POE](https://www.waveshare.com/esp32-p4-eth.htm?sku=34247) | ESP32-P4 Ethernet and PoE controller | Recommended for PoE use. Rock-stable in testing and lower power consumption than the ESP32-S3-based board. |
| [Waveshare ESP32-S3-ETH-POE](https://www.waveshare.com/esp32-s3-eth.htm?sku=28771) | ESP32-S3 Ethernet and PoE controller | Not recommended for PoE use. The board experienced ESP32 reboots, possibly related to the W5500 Ethernet path. |
| [SB Components Pico 3V Relay HAT](https://github.com/sbcshop/Pico-3V-Relay-HAT) | Relay interface | Used to drive the Gradhermetic ISG-83 control inputs. |

The relay HAT and controller must be electrically compatible with the ISG-83 interface. Confirm voltage levels, isolation, relay contact ratings, and wiring before connecting the blind controller.

## Available languages

The following entity label packages are available:

- [English](confs/supergradhermetic-labels-en.yaml), available for English Home Assistant entity names.
- [French](confs/supergradhermetic-labels-fr.yaml), available for French Home Assistant entity names.
- [Spanish](confs/supergradhermetic-labels-es.yaml), available for Spanish Home Assistant entity names.

To change the language, select the desired label file in the `files` list of the `packages` section of your Device Builder configuration.

## Requirements

- Home Assistant with the ESPHome Device Builder add-on.
- A supported ESP32 board and the matching board profile.
- A network connection to the device during compilation, upload, or OTA updates.
- Internet access from the Device Builder host to fetch the component and packages from GitHub.

## Getting started (ESPHome Device Builder)

This component is used from **Home Assistant's ESPHome Device Builder** through remote `packages` and `external_components`; no manual clone of the repository is needed:

1. Create a new device in **ESPHome Device Builder**.
2. Copy the following configuration and update the `packages` and `external_components` sections to pull directly from GitHub:

```yaml
# SuperGradhermetic ESPHome
substitutions:
  name: "sgh-room-1"
  friendly_name: "SGH Room 1"
  ethernet_mac_address: "00:01:02:03:04:05"

  ## Blind specific data
  supergradhermetic_open_duration: "xxXms" # Mandatory
  supergradhermetic_close_duration: "xxXms" # Mandatory
  supergradhermetic_closed_blind_to_slat_low_position_duration: "xxXms" # Mandatory
  supergradhermetic_closed_blind_to_slat_high_position_duration: "xxXms" # Mandatory
  # supergradhermetic_slat_orientation_unit_duration: "xxXms"
  # supergradhermetic_slat_orientation_full_duration: "xxXms"

  ## Board specific data

  ### ISG command Relays
  # supergradhermetic_isg_relay_a_gpio: "GPIOxx" # Mandatory if it defers from board support file
  # supergradhermetic_isg_relay_b_gpio: "GPIOxx" # Mandatory

  ### Blind Buttons (Up, Down; Stop: Up+Down)
  # supergradhermetic_blind_button_up_gpio: "GPIOxx" # Optional
  # supergradhermetic_blind_button_down_gpio: "GPIOxx" # Optional

  ### Door/Window sensor
  # supergradhermetic_door_window_sensor_detect_gpio: "GPIOxx" # Optional
  # supergradhermetic_door_window_sensor_tamper_gpio: "GPIOxx" # Optional
  # supergradhermetic_door_window_sensor_device_class: "window"


external_components:
  - source: github://QuenotteKst/esphome-supergradhermetic@main
    components: [ supergradhermetic ]
    refresh: always

packages:
  remote_package:
    url: https://github.com/QuenotteKst/esphome-supergradhermetic
    ref: main
    refresh: always
    files: [
            ## Boards (required one in the list)
            confs/bsp_waveshare_esp32-p4-eth_r3.x.yaml,
            # confs/bsp_waveshare_esp32-p4-eth_r1.x.yaml,
            # confs/bsp_waveshare_esp32-s3-eth.yaml,

            ## Configuration
            confs/blind.yaml, # required
            confs/debug.yaml, # required
            confs/supergradhermetic.yaml, # required
            confs/sensors.yaml, # required

            ## Language
            confs/supergradhermetic-labels-en.yaml # English
            # confs/supergradhermetic-labels-fr.yaml # French
            # confs/supergradhermetic-labels-es.yaml # Spanish
           ]

# Enable logging
logger:
  # level: VERY_VERBOSE

# Enable Home Assistant API
api:
  encryption:
    key: !secret sgh_room_1_supergradhermetic_api_key

ota:
  - platform: esphome
    encryption:
```

3. Adjust your device `substitutions` (names, network, GPIOs, and measured blind durations).
4. Click **Install** to compile and upload the firmware.


For an initial installation, test relay direction, stop behavior, end positions, local buttons, and sensor polarity before normal operation.

## Configuration model

The component is configured through the `substitutions` of your Device Builder configuration. Blind timing substitutions:

- `supergradhermetic_open_duration` and `supergradhermetic_close_duration` for full travel (mandatory).
- `supergradhermetic_closed_blind_to_slat_low_position_duration` and `supergradhermetic_closed_blind_to_slat_high_position_duration` for slat transitions (mandatory).
- `supergradhermetic_slat_orientation_unit_duration` and `supergradhermetic_slat_orientation_full_duration` for orientation control (optional, defaults `100ms` and `1500ms` defined in `confs/blind.yaml`).
- `supergradhermetic_blind_to_slat_end_wait_duration` and `supergradhermetic_motor_security_duration` for transition and motor protection delays (optional, defaults `1000ms` and `500ms` defined in `confs/blind.yaml`).

Board GPIO substitutions:

- `supergradhermetic_isg_relay_a_gpio` and `supergradhermetic_isg_relay_b_gpio` for the ISG command relays. Defaults are defined in the selected board profile (`confs/bsp_*.yaml`).
- `supergradhermetic_blind_button_up_gpio` and `supergradhermetic_blind_button_down_gpio` for the optional local buttons. Defaults are defined in the selected board profile (`confs/bsp_*.yaml`).
- `supergradhermetic_door_window_sensor_detect_gpio` and `supergradhermetic_door_window_sensor_tamper_gpio` for the optional door/window inputs. Disabled by default in the selected board profile (`confs/bsp_*.yaml`).

Button and door/window GPIOs can be disabled by setting their substitutions to an empty string (`""`).

Door/window sensor type substitution:

- `supergradhermetic_door_window_sensor_device_class` sets how the sensor is presented in Home Assistant: `"window"` or `"door"` (optional, default `"window"` defined in `confs/sensors.yaml`).

## Diagnostics and troubleshooting

The component exposes diagnostic entities for inspecting the state machine and position tracking. Enable ESPHome logging while commissioning a device:

```yaml
logger:
  level: DEBUG
```

Useful checks include:

- Confirming the relay GPIO mapping and motor direction.
- Comparing measured full-travel time with `open_duration` and `close_duration`.
- Checking that the target and reported positions converge.
- Verifying door/window and tamper input polarity.
- Confirming that the board profile matches the actual ESP32 revision and Ethernet hardware.

## License

This project is licensed under the GNU Affero General Public License v3.0. See [LICENSE](LICENSE) for the full text.

## Legal notice

Gradhermetic is the brand associated with the SuperGradhermetic blind product and its ISG-83 interface. These names and products belong to their respective owner. This project is an independent, community-developed ESPHome component and is not affiliated with, endorsed by, sponsored by, or officially supported by Gradhermetic.

This project is provided without any warranty. Users are responsible for confirming compatibility with their own installation, respecting applicable licenses and trademarks, and ensuring that electrical work and blind control systems are installed and operated safely.
