# VWCDC_BM83 • ESP32 OTA triggers on HW 0.1

[OtaTrigger.h](OtaTrigger.h) is a standalone C++11 detector. It emits one request to enter service mode. The [CDC application](../src/main.cpp) does not yet invoke the detector or install updates. Host tests cover the detector. Testing on the ESP32 and with a Concert radio remains open.

## Integration

Use one `OtaTrigger` instance in a single application task. Process events in order. Pass monotonic milliseconds as `uint32_t`.

| Source | Input | Result |
|---|---|---|
| Radio in CDC mode | Press **CD6 → CD1 → CD6 → CD1 → CD6** within 5,000 ms from first to last press. | `Request::Radio` |
| SW2 after a normal boot | Release the button, then hold it for 5,000 ms. | `Request::Button` |

- Call `selectDisc(now, number)` only for a new disc button press (1–6). Filter repeats. Ignore status frames and automatic disc changes. Call `cancelRadio()` on CDC exit, another user command or loss of the radio session. Check the Concert logs for all five distinct commands.
- Configure GPIO0 as an input after boot. Call `pollButton(millis(), digitalRead(0) == LOW)` about every 10 ms. The detector debounces for 30 ms and requires a stable release before arming and before each new request. Holding SW2 at reset selects the UART bootloader.
- Ignore `Request::None`. Send either positive result to the same service handler. Ignore duplicate requests while in service mode. Wait for SW2 to be released before resetting.

## Planned update flow

Keep Wi-Fi off by default. On request, start a local access point with an individual WPA2 password and serve the panel at `192.168.4.1`. The proposed SSID is `VWCDC_BM83-Service`. Stop the access point after five minutes if no transfer starts. Require authentication, signature verification and an image compatibility check before installation. On the 8 MB module, reserve `otadata` and two application partitions. Enable rollback and confirm a new image only after a successful self-test.

Require stable ACC and main power before starting. Hold GPIO12 high during flash writes and suspend the normal `AccTimer` shutdown deadline until the write finishes or is safely aborted. Read ACC on GPIO32 before restarting. If ACC drops, skip the software reset, finish the write safely and shut down. The next ACC power-up starts the selected image. Q6 cannot keep power on through reset without ACC or after loss of the permanent 12 V supply.

## Host tests

From `firmware/OTA/` run

```sh
g++ -std=c++11 -Wall -Wextra -Werror test_trigger.cpp -o test_trigger
./test_trigger
```

Tests cover valid and invalid sequences, 5,000 and 5,001 ms boundaries, mode changes, switch bounce, a button held at boot, one-shot operation and timer wraparound. Wi-Fi and flash writes are outside their scope.
