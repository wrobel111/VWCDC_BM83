# VWCDC_BM83 hardware • HW 0.1

**27 December 2026 · KiCad 9.0.2 · Bench prototype · Unrouted PCB**

HW 0.1 is the new name for revision 3.9.3 with the 85 × 70 mm layout. The name change preserves the circuit, placement and parts selection. CDC firmware is versioned independently at FW 1.2.

Open [vwcdc_bm83.kicad_pro](vwcdc_bm83.kicad_pro) in KiCad 9. Keep the directory structure intact. The A3 schematic has an index and eight functional sheets.

## Design files

| File | Contents |
|---|---|
| [Schematic](vwcdc_bm83.kicad_sch) · [PDF](../docs/VWCDC_BM83-HW-0.1-schematic.pdf) | Hierarchy, circuit notes, pin assignments and operating modes |
| [PCB](vwcdc_bm83.kicad_pcb) · [Placement guide](../docs/VWCDC_BM83-HW-0.1-PCB-85x70.pdf) | Editable placement and nets. The guide includes a full-size print on page 2 and service settings on page 3. |
| [BOM workbook](../manufacturing/BOM/VWCDC_BM83-HW-0.1-BOM.xlsx) · [Full CSV](../manufacturing/BOM/BOM-HW-0.1-0603.csv) | Part specifications, catalog links, assembly method and all 192 references |
| [JLCPCB SMT](../manufacturing/BOM/JLCPCB-HW-0.1-SMT.csv) · [Other items](../manufacturing/BOM/Non-JLCPCB-HW-0.1.csv) | 48 SMT order codes and 165 parts per PCB. Separate list for hand assembly, C51, DNP and PCB pads. |
| [GPIO](../docs/GPIO-HW-0.1-0603.csv) · [Connectors](../docs/Connectors-HW-0.1-0603.csv) | ESP32 assignments and connector pinouts |
| [Net comparison](../docs/checks/Net-check-HW-0.1.csv) · [ERC](../docs/checks/ERC-HW-0.1.txt) · [DRC](../docs/checks/DRC-placement-HW-0.1.json) | Expected changes from 3.9.2, exported pins, checks and unrouted connections |
| [Power hold](../firmware/PowerHold/) · [OTA](../firmware/OTA/) | Separate bench sketch, trigger detector and integration instructions |

### KiCad 9 compatibility

The KiCad 9 conversion corrected the D16 (BAV99) symbol in the connector sheet and symbol library, then converted the PCB and footprints. The export retains 192 components, 188 nets and 622 pin assignments. Placement checks cover orientation, 656 pads, three keepouts and the board outline.

The project [footprint table](fp-lib-table) points to 29 local footprints in [Lib9](Lib9/) and four in [VWCDC_BM83.pretty](VWCDC_BM83.pretty/). Global libraries remain untouched. Optional 3D models are excluded. Recheck U3 and U13 keepout layers if the layer count changes.

Standard footprints and the U3 base footprint come from the [KiCad Community libraries](https://gitlab.com/kicad/libraries/kicad-footprints). The local versions use KiCad 9 syntax, remove duplicate references and adapt module keepouts to four layers. See the [CC BY-SA 4.0 license with the KiCad exception](Lib9/LICENSE.txt).

## Wiring and service

### Harness changes

**Disconnect power before moving contacts.** On a 3.9 harness, move TEL-MUTE from X1.11 to X1.15. Leave X1.11 empty. Never bridge the two positions. Use the cavity numbers on the plug housing. The placement drawing shows the board from above. Check continuity to the radio mute input and check for shorts to X1.14 (IGN) and X1.16 (+12 V).

| Pin | 3.9 | HW 0.1 |
|---|---|---|
| X1.7 | NC | NC |
| X1.11 | RADIO_TEL_MUTE | NC |
| X1.15 | NC | RADIO_TEL_MUTE |

U3 GPIO27, Q3, D10 and the drive polarity remain unchanged. D10 now sits by X1.15. Check the route to Q3 and provide a short ground return from D10.2. Previous layout tests do not cover this board outline.

**Revision 3.3 harnesses** used X1.15 for Rem-C and X2.4 for ground. Remove the old X2.4 ground before moving Rem-C to X2.4 (REMC_OUT). X2.3 is the input. Supply ground is X1.8. Check continuity with all power removed.

### BM83 service modes

J3 and five mechanical jumpers were removed after 3.9.2. JP7 BAT connects U12 to U13 BAT_IN. JP8 ISO EN connects U10 EN2 to AGND_ISO. R79 (10 kΩ, 0603, C25804) adds one SMT part using an existing order code. JP6, JP7 and JP8 have no copper bridge or paste on the bare board.

**Solder JP7 closed after assembly.** For radio operation, leave JP6 and JP8 open.

| Mode | JP6 TEST | JP7 BAT | JP8 ISO EN | Connection |
|---|---|---|---|---|
| Radio | Open | Closed | Open | ESP32 through the isolators |
| USB DFU | Open | Open | Closed | J2 to PC, isUpdate USB HID |
| UART test | Closed | Open | Closed | J4 to 3.3 V adapter, ADAP_IN via J2, SW3, isUpdate COM |

With U10 powered, closing JP8 releases RX_BM, MFB and the reset drive through Q4. TX_BM and TX_IND remain connected. R70 and R76 remain fitted. Disabling EN2 does not protect the inputs of unpowered isolators.

J2 has four top-side wire pads, 3.1 × 1.7 mm on 2.54 mm centers, without holes or paste. From the antenna edge down the order is **4 AGND_ISO, 3 D+, 2 D−, 1 +5 V**. Pin numbering follows 3.9.2. D13 and C64 remain in the circuit. Add cable strain relief.

1. Disconnect every power source and service cable before changing jumpers. Use a bench supply. Verify that JP7 is open with a meter before applying power to J2.
2. Maintain 12 V at X1.16 and active ACC at X1.14 relative to X1.8. Check +3V3_BT and +5V_ISO against AGND_ISO and verify that U10.10 is low. Never run BM83 from USB alone with the board off.
3. For USB DFU, connect J2 to the PC. USB HID requires compatible BM83 firmware. For UART, supply 5 V at J2.1 relative to J2.4, connect the adapter to J4, then press and release SW3. **Keep 5 V off J4 and BAT_IN.**
4. Unplug the UART adapter, USB and J2 power before removing 12 V and ACC. Restore radio settings with power off. On the prototype, verify ADAP_IN startup, MFB, RST_N and TX_IND. Check power-up and shutdown sequencing on an oscilloscope.

### UART headers

J1 and J4 are vertical 1×3 headers on 2.54 mm centers. Viewed from the component side with antennas at the top, square pin 1 is at the top. Use the three adjacent contacts on a GZU V2.2 or HW-597 adapter with a straight cable. The board labels describe the board's RX and TX directions.

| Adapter | PCB pin | J1 left, ESP32 | J4 right, BM83 |
|---|---|---|---|
| TXD | 1 RX | PROG_RX, GPIO3 | RX_BM, U13.29 |
| RXD | 2 TX | PROG_TX, GPIO1 | TX_BM, U13.30 |
| GND | 3 G | GND | AGND_ISO |

- Leave adapter 5V, VCC and 3V3 disconnected. Measure idle TXD relative to adapter ground. Expect about 3.3 V. Do not connect a 5 V signal.
- Power the board separately through reset and programming. J1 no longer carries +3V3, EN or IO0. Hold BOOT (SW2), press and release RESET (SW1), then release BOOT.
- J4.3 is AGND_ISO. TX_IND remains connected to U11.11. Set the BM83 service jumpers before using J4.
- Use one service interface at a time. Connecting J1 alongside J2 or J4 to the same PC can link GND and AGND_ISO through USB ground.

### ESP32 update requests

Keep the BM83 jumpers in radio mode. With CDC selected, press CD6 → CD1 → CD6 → CD1 → CD6 within five seconds. Alternatively, hold SW2 for five seconds after normal startup. The [OTA detector](../firmware/OTA/) still needs application integration and an updater. The PowerHold sketch is for separate bench tests.

## Circuit notes

### Audio and microphone

Both microphone options retain R61 and C61. JP2 defaults to 1–2. R47 and R56 are 0 Ω UNI-ROYAL 0603WAF0000T5E, C21189.

| Microphone | JP3 | JP4 | JP5 |
|---|---|---|---|
| Audi OEM, default | Closed | 1–2 | Open |
| Passive electret | Open | 2–3 | Closed |

Never close JP3 and JP5 together. For the electret, open JP3 before changing JP4 and closing JP5.

### Logic and isolation

U4 (SN74AHCT541PWR, TSSOP-20) replaces two buffers. U6 and C17 were removed. U4F shows power and C14 near pin 20. U4G shows common enables and unused channels. Pins 1, 19, 7, 8, 9 and 10 connect to GND. Outputs 11–13 remain open. U5, U7 and U8 stay in place.

| U4 channel | Input → output | Function |
|---|---|---|
| A | 2 → 18 | CDC clock via R13 |
| B | 3 → 17 | CDC data via R14 |
| C | 4 → 16 | CAN STB |
| D | 5 → 15 | CAN EN |
| E | 6 → 14 | TWAI TX to transceiver TXD |

- U10 and U11 are ISO7241CDWR isolators. Both EN1 pins and U11 EN2 tie to their local rails. R79 pulls U10 EN2 high and JP8 can pull it to AGND_ISO. U10 spans +3V3 and +3V3_BT. U11 spans +3V3 and +5V_ISO.
- U3 remains ESP32-WROOM-32E-N8. Q2–Q6 are BSS138 devices. Use the existing TJA1055T for U8. The simplified Rem-C input keeps U7 and omits Q7.

### Regulators and protection

- U12 uses the same AP2112K-3.3TRG1 as U2, with separate AGND_ISO. C34 was removed. Pin 4 is NC. C35 is 10 µF.
- U1 uses R4 = 47 kΩ and R5 = 10 kΩ in parallel with R77 = 18 kΩ for a nominal 4.987 V at VREF = 0.6 V. R77 now belongs to U1. Older designs used the reference in Rem-C.
- U9 (LM317LBDR2G) uses R29 = 200 Ω in parallel with R78 = 2.2 kΩ from OUT to ADJ. R30 = 1 kΩ connects ADJ to AGND_ISO. With 1.25 V and 50 µA the expected output is about 8.118 V. R51 and R71 are rated at 0.25 W.
- L1 is a Sunltech SLO0630H6R8MTT, 6.8 µH. Its custom footprint has two 1.95 × 3.00 mm pads with a 3.60 mm gap. FB1 is a Sunlord GZ2012D601TF, 600 Ω at 100 MHz, 0805.
- D5–D10 are unidirectional CBI ESD3Z6V0 devices in SOD-323, pin 1 to signal and pin 2 to GND. D2 is SMBJ24CA and D11 is PESD1CAN. D13 (USBLC6-2SC6) uses pins 1 and 6 for D−, 3 and 4 for D+, 2 for AGND_ISO and 5 for USB_VBUS. Route each data line from J2 through its matching pad pair to U13.

### Capacitors

Use the BOM for purchase specifications. The schematic may list only capacitance or minimum voltage. All fitted Class II MLCCs use X7R. The microphone path also uses C0G and film capacitors.

| References | Selection |
|---|---|
| C9, C11, C35, C47, C54, C57, C63 | 10 µF, 6.3 V X7R 0603, C3039698 |
| C3, C26, C27, C28, C29, C44–C46 | 10 µF, 50 V X7R 1206, C89632. C26 was enlarged from 0603. |
| C6, C7 | 22 µF, 10 V X7R 1206, C87996 |
| C25 | 1 µF, 50 V X7R 0603, C90540. Previously 330 nF. |
| C24, C58 | 4.7 µF, 16 V X7R 0603, C389010 |
| C39, C42, C53 | 330 pF, 330 pF and 150 pF respectively, C0G |
| C1, C49 | 47 µF, 35 V electrolytic, C2163644 |
| C51 | 100 nF MKS, provisional 1210. Select a part and confirm physical dimensions. |

## PCB placement and assembly

The proposed four-layer board uses top-side placement. On 26 December 2026 the board shrank by 15 mm in width and 20 mm in height, from 9,000 to 5,950 mm². The change preserved the schematic, footprints, rotations, net assignments, design rules, BOM and firmware.

- One visible reference remains per component after removing 182 duplicates. J1, J2, J4 and JP6–JP8 use F.Silkscreen. The other 186 use F.Fab. Check for duplicate text after reloading standard footprints.
- Relative to the upper left board corner, the X1 and X2 origins are (52.0, 60.4) and (14.0, 60.4) mm. Pad 1 centers are 38 mm apart. JP6–JP8 remain in one row.
- The line at x = 42 mm marks the digital and audio domains. It has no physical slot or safety isolation rating. Keep shared copper out of the barrier area. Check both X1 return paths, especially R47 and R46. X1.15 and D10 sit on the digital side.
- The antennas project about 6.3 and 9.7 mm beyond the top edge. Allow at least the overhang plus clearance for the enclosure, cables, latches and service access. Preserve both antenna keepouts. U3 uses an ESP32-WROOM-32D footprint with a relocated pin 1 marker and unchanged pad geometry. Its pad 39 thermal holes set the 0.20 mm minimum drill. Confirm drill capability and underside pad assembly on both modules.
- Verify enclosure fit, mounting points, plug orientation and production markings before routing. Use the full-size template on page 2 of the placement guide. Choose the stackup and USB pair geometry, minimize the U1 return loop and provide U17 cooling.

Use only the SMT CSV for an Economic PCBA quotation. The audit counted 21 Basic and 27 Extended codes. Check stock, classifications, rotations and assembly eligibility again before ordering. Allow for 12 hand-fitted parts plus the required C51 per board. Use existing U8 stock. Omit C48 and R50. Jumpers and test points are bare board features. Exclude separately assembled parts from placement and stencil data as appropriate.

## Checks and prototype testing

KiCad 9.0.2 ERC reports zero errors and zero warnings. The net comparison covers 188 nets and 622 pins against expected changes from 3.9.2. GPIO assignments remain unchanged. PCB checks report no schematic mismatches or other placement violations. **440 connections remain unrouted.** Complete routing, pours and final DRC before fabrication. No production files or CPL have been generated.

- Measure PS1 load, U9 input, U9/U12/U17 temperatures and C63 voltage under load (minimum 3.2 V). Check isolators with one rail missing, CAN reset states, X2.3 voltage, ripple and startup under Wi-Fi load.
- Verify voltage across the 6.3 V MLCCs in normal and service modes. Test supply transient protection before in-vehicle operation.
- Keep PWR_HOLD active through OTA writes. GPIO12 releases the hold at reset. Check ACC loss and recovery using the PowerHold sketch.

## References


- [Microchip BM83 EVB, chapter 5](https://www.microchip.com/content/dam/mchp/documents/WSG/ProductDocuments/UserGuides/BM83-Bluetooth-Audio-Development-Board-User-Guide-DS50002902B.pdf), [Espressif OTA](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/ota.html)

- [TI SN74AHCT541](https://www.ti.com/lit/ds/symlink/sn74ahct541.pdf), [ISO7241C](https://www.ti.com/lit/ds/symlink/iso7241c.pdf), [LMR51430](https://www.ti.com/lit/ds/symlink/lmr51430.pdf)
- [Diodes AP2112](https://www.diodes.com/assets/Datasheets/AP2112.pdf), [onsemi LM317L](https://www.onsemi.com/pdf/datasheet/lm317l-d.pdf), [ST USBLC6-2](https://www.st.com/resource/en/datasheet/usblc6-2.pdf)
- [Sunltech SLO0630H Rev.03, page 1](https://jlcpcb.com/api/file/downloadByFileSystemAccessId/8588886483486838784)
- [Microchip BM83](https://onlinedocs.microchip.com/oxy/GUID-414904F5-364E-4377-B959-9226AD29D6A9-en-US-8/GUID-495EA464-310A-41EC-A892-5E46727B10FC.html), [Espressif ESP32-WROOM-32E](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.pdf)
- [JLCPCB manufacturing capabilities](https://jlcpcb.com/capabilities/Capab)

The v2 project credits wrobel111 under [GPL-3.0](../LICENSE). KiCad library files and derivatives follow the [KiCad library license](https://www.kicad.org/libraries/license/).
