# VWCDC_BM83

**ESP32-based CD Changer Emulator with Bluetooth Audio and Hands-Free Support**

VWCDC_BM83 lets an ESP32 exchange CD changer (CDC) commands and status frames with an Audi Concert head unit. The board design adds a Microchip BM83 Bluetooth module, stereo playback, a hands-free microphone path and low-speed CAN.

[**Schematic**](docs/VWCDC_BM83-HW-0.1-schematic.pdf) · [**PCB placement and 1:1 template**](docs/VWCDC_BM83-HW-0.1-PCB-85x70.pdf) · [**BOM**](manufacturing/BOM/VWCDC_BM83-HW-0.1-BOM.xlsx) · [**GPIO**](docs/GPIO-HW-0.1-0603.csv) · [**Connector pinouts**](docs/Connectors-HW-0.1-0603.csv)

## Project status

| Component | Version | What works and what remains |
|---|---|---|
| [Hardware](hardware/) | HW 0.1 | KiCad 9, 85 × 70 mm, four layers, 192 components placed. Routing and mechanical checks remain. |
| [CDC firmware](firmware/src/main.cpp) | FW 1.2 | The ESP32 handles the changer protocol. BM83 control, hands-free audio switching, CAN and power hold still require integration. |
| [Power hold](firmware/PowerHold/) and [OTA triggers](firmware/OTA/) | Bench tests | Separate sketch and host tests. The trigger detector recognizes update requests. The updater itself is pending. |

**Do not order the board yet.** The layout has 440 unrouted connections and no copper pours. The [ERC and DRC reports](docs/checks/) cover the placement stage. Use the [assembly files](manufacturing/BOM/) for planning and quotations.

Hardware and firmware are versioned independently. The tag formats are `hw-v0.1` and `fw-v1.2`. HW 0.1 corresponds to the former 3.9.3 design with the 85 × 70 mm layout.

## Open the hardware

Clone or download the whole repository. Open [hardware/vwcdc_bm83.kicad_pro](hardware/vwcdc_bm83.kicad_pro) in KiCad 9 with the local libraries in place. The [hardware guide](hardware/README.md) covers jumper settings, programming, service procedures and wiring changes. **Check the harness first.** HW 0.1 uses X1.15 for TEL-MUTE and X2.4 for REMC_OUT.

## Build the firmware

Open the repository root or `firmware/` in PlatformIO. Both use [the same board settings](firmware/platformio.ini).

```sh
pio run -e az-delivery-devkit-v4
```

FW 1.2 uses the legacy `driver/rmt.h` receiver. The build pins `espressif32@6.12.0` until the receiver is ported to the newer RMT API. The debug UART runs at 9600 baud. The [CDC logic analyzer captures](docs/measurements/) are sigrok sessions.

The AZ-Delivery development board profile assumes 4 MB of flash. HW 0.1 specifies an 8 MB ESP32-WROOM-32E-N8. Select an OTA partition layout before integrating updates. Before using this build on HW 0.1, review the SPI initialization. GPIO19 and GPIO5 serve as BM_RESET and SEL_CDC_N on this board. Implement BM83 and power-hold control before testing the full system.

### Run host tests

From the repository root, use a C++11 compiler to test ACC timing and the two OTA triggers.

```sh
cd firmware
g++ -std=c++11 -Wall -Wextra -Werror test.cpp -o test_timer
./test_timer
g++ -std=c++11 -Wall -Wextra -Werror OTA/test_trigger.cpp -o OTA/test_trigger
./OTA/test_trigger
```

## Credits and licensing

The firmware builds on [Daniel Kern's VWCDC](https://github.com/NullString1/VWCDC), adapted by [wrobel111](https://github.com/wrobel111). Earlier implementations include [vwcdavr](https://github.com/tomaskovacik/vwcdavr) and [VAG CDC Faker](https://schuett.io/2013/09/avr-raspberry-pi-vw-beta-vag-cdc-faker/).

[GPL-3.0](LICENSE) · [KiCad library license](hardware/Lib9/LICENSE.txt) · [Report an issue](https://github.com/wrobel111/VWCDC_BM83/issues)
