// =============================================================================
// VWCDC_BM83 - ESP32 CD Changer Emulator
// =============================================================================
// Created: 2024-03-01
// Last Modified: 2026-12-27
// Created by: Daniel Kern (NullString1)
// Modified by: Mateusz Wrobel (wrobel111)
// Description: Emulates a CD changer for VW, Audi, Skoda and Seat head units.
// BM83 control is pending integration.
// Related Projects: tomaskovacik/vwcdavr, shyd/avr-raspberry-pi-vw-beta-vag-cdc-faker,
//                   k9spud/vwcdpic
// License: GPL-3.0
// Version: 1.2
// Website: https://nullstring.one
// Repository: https://github.com/wrobel111/VWCDC_BM83
// Upstream: https://github.com/NullString1/VWCDC
//
// =============================================================================
// HARDWARE CONNECTIONS
// =============================================================================
// | Name    | ESP32 Pin | Radio Pin  | Purpose                              |
// |---------|-----------|------------|--------------------------------------|
// | SCLK    | GPIO18    | CDC CLOCK  | SPI Clock (62.5kHz)                  |
// | MOSI    | GPIO23    | DATA IN    | Data from ESP to radio (SPI output)  |
// | DATA OUT| GPIO4     | DATA OUT   | Radio button commands (RMT input)    |
//
// =============================================================================
// PROTOCOL OVERVIEW
// =============================================================================
// The VAG CD changer protocol uses two separate communication methods:
//
// 1. SPI OUTPUT (ESP -> Radio): Used to tell the radio about our "CD changer"
//    - 8 bytes sent at 62.5kHz MSB first, SPI Mode 1
//    - Byte timing: 874µs between each byte
//    - Format: 0x34, CD#, TR#, MIN, SEC, MODE, STATUS, 0x3C
//    - Sent continuously every ~50ms to maintain connection
//
// 2. PULSE-WIDTH INPUT (Radio -> ESP): Used to receive button presses from radio
//    - Based on inverted NEC infrared protocol (not standard NEC!)
//    - Idle state: HIGH (5V)
//    - Start bit: 9ms LOW, 4.55ms HIGH
//    - Logic 1: ~600µs LOW, ~1700µs HIGH
//    - Logic 0: ~600µs LOW, ~600µs HIGH
//    - Data format: 4 bytes (32 bits total)
//      Byte 0: 0x53 (prefix 1)
//      Byte 1: 0x2C (prefix 2)
//      Byte 2: Command byte
//      Byte 3: Inverse of command byte (checksum)
//
// =============================================================================
// RMT PERIPHERAL
// =============================================================================
// The ESP32's RMT (Remote Control) peripheral is ideal for decoding the
// pulse-width modulated signal from the radio. It operates independently of
// the CPU and can capture timing data without software intervention.
//
// Key RMT features used:
// - Hardware-based pulse width measurement
// - Independent clock (APB bus @ 80MHz, divided by clk_div=80 = 1µs ticks)
// - Ring buffer for non-blocking data capture
// - Active low mode for inverted NEC signaling
//
// =============================================================================

// Uncomment to enable debug output on Serial (9600 baud)
#define DEBUG

// =============================================================================
// CDC PROTOCOL CONSTANTS - INPUT (RADIO -> ESP)
// =============================================================================
// These define the byte values used in our pulse-width messages from the radio

#define CDC_PREFIX1   0x53      // First byte of radio -> changer command packet
#define CDC_PREFIX2   0x2C      // Second byte of radio -> changer command packet

#define CDC_LOAD_CD        0x01  // Load CD command, usually not used
#define CDC_PLAY_HOLD      0x03  // Mix button held down, RCD300 only
#define CDC_ENABLE_MK      0x08  // Enable command, Mk/Concert1 variant
#define CDC_CD1            0x0C  // Select CD 1
#define CDC_DISABLE        0x10  // Head unit mode change / disable playing
#define CDC_CHANGE_CD      0x14  // Change CD marker, changer ignores, no ACK
#define CDC_PREV_CD        0x18  // Previous CD, Audi Concert head unit
#define CDC_CD5            0x2C  // Select CD 5
#define CDC_TP_INFO        0x30  // TP info / TP button pressed
#define CDC_NEXT_CD        0x38  // Mk Concert1 LOAD CD / MINQUIRY; sometimes next CD
#define CDC_CD3            0x4C  // Select CD 3
#define CDC_SEEK_RWD       0x58  // Seek reverse
#define CDC_MIX_CD         0x60  // MIX current disc
#define CDC_UP_MK3         0x68  // UP, Mk3 head unit
#define CDC_PREV           0x78  // Previous track / DOWN
#define CDC_CD2            0x8C  // Select CD 2
#define CDC_SCAN           0xA0  // Scan mode
#define CDC_POWER_ON_CD    0xA4  // Power ON CD mode / Audi Concert init signal
#define CDC_DOWN_MK3       0xA8  // DOWN, Mk3 head unit only
#define CDC_CD6            0xAC  // Select CD 6
#define CDC_CD4            0xCC  // Select CD 4
#define CDC_SEEK_FWD       0xD8  // Seek forward
#define CDC_MIX_ALL        0xE0  // MIX all discs
#define CDC_ENABLE         0xE4  // Enable / CDC active
#define CDC_NEXT           0xF8  // Next track / UP

// =============================================================================
// CDC OUTPUT FRAME TYPES - ESP -> Radio
// =============================================================================

#define CDC_FRAME_IDLE          0x74
#define CDC_FRAME_STATUS        0x34

#define CDC_FRAME_IDLE_END      0x7C
#define CDC_FRAME_STATUS_END    0x3C

// =============================================================================
// CDC OUTPUT FRAME PLAYBACK MODE BYTES - byte B5 in ESP -> radio frames
// =============================================================================
// These define the mode/status byte values we send to the radio in our status packets

#define CDC_FRAME_PLAYBACK_MODE_NORMAL      0xFF  // Normal playback / no mix / no scan
#define CDC_FRAME_PLAYBACK_MODE_ANNOUNCE    0xB7  // Disc announce frame mode

// These still need verification on your radio:
#define CDC_FRAME_PLAYBACK_MODE_SCAN        0x00  // TODO: verify
#define CDC_FRAME_PLAYBACK_MODE_SHUFFLE     0x55  // TODO: verify

// =============================================================================
// CDC OUTPUT FRAME STATE BYTES - byte B6 in ESP -> radio frames
// =============================================================================
// These define the state byte values we send to the radio in our status packets


#define CDC_FRAME_STATE_IDLE       0x8F  // Idle / presence frame state
#define CDC_FRAME_STATE_INIT_PLAY  0xEF  // Init-play state
#define CDC_FRAME_STATE_LEAD_IN    0xAE  // Play lead-in state
#define CDC_FRAME_STATE_PLAY       0xCF  // Normal play state
#define CDC_FRAME_STATE_ANNOUNCE   0xFF  // Disc announce / loaded-disc frame


// =============================================================================
// HARDWARE PIN DEFINITIONS
// =============================================================================
// GPIO4: Connected to radio's DATA OUT pin
// This receives button press signals from the radio
// Using GPIO4 because:
// - Not used by SPI (SPI uses GPIO18, 19, 23)
// - Not used by default Arduino functions
// - Supports RTC wakeup (not needed here but good to have)
#define RADIO_OUT_PIN 4
#define LED_PIN 2

// =============================================================================
// INCLUDES
// =============================================================================
#include <Arduino.h>              // Arduino framework
#include <SPI.h>                  // SPI communication
#include <driver/rmt.h>           // ESP32 RMT peripheral
#include <freertos/FreeRTOS.h>   // FreeRTOS for tasks/queues
#include <freertos/queue.h>      // Queue implementation

// =============================================================================
// DEBUG MACROS
// =============================================================================
// Conditional debug output - only compiles Serial.print statements when DEBUG
// is defined. This saves memory and CPU when not debugging.
#ifdef DEBUG
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)
#define DEBUG_PRINT_HEX(x) Serial.print(x, HEX)
#define DEBUG_PRINTLN_HEX(x) Serial.println(x, HEX)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINT_HEX(x)
#define DEBUG_PRINTLN_HEX(x)
#endif

// =============================================================================
// CDC STATE - tracks the state of the emulated CD changer
// =============================================================================

enum CdcState {
  CDC_STATE_IDLE,
  CDC_STATE_INIT_PLAY,
  CDC_STATE_ANNOUNCE_DISC,
  CDC_STATE_LEAD_IN,
  CDC_STATE_PLAY,
  CDC_STATE_DISABLED,
  CDC_STATE_SEEK_FORWARD,
  CDC_STATE_SEEK_REVERSE
};

// =============================================================================
// GLOBAL VARIABLES
// =============================================================================

// Ring buffer handle for RMT data - stores received pulse timing data
static RingbufHandle_t rmt_ringbuf = NULL;

// Timer tracking for periodic status packet transmission
volatile long prevMillis = 0;

// Flag to enable input handling - disabled during initialization to prevent
// interfering with the critical startup sequence. Radio may send spurious
// signals during boot which we should ignore.
volatile bool input_enabled = false;

// Current playback state - these are sent to the radio in our status packets
uint8_t cd = 1;      // Current CD number (1-6)
uint8_t tr = 1;      // Current track number (1-99)
uint8_t playback_mode = CDC_FRAME_PLAYBACK_MODE_NORMAL;  // Current playback mode

// Number of CDs currently "loaded" in the changer (1-6), You can set this to match the number of CDs you want to emulate. 
// The radio will show this number in the display and allow you to select between them. 
uint8_t cd_loaded = 4; 

// Queue for storing decoded commands - the RMT task decodes commands and places
// them here, then the main loop processes them. This prevents blocking the
// RMT peripheral.
QueueHandle_t cmd_queue;

// Acknowledgment packet counter - when we receive a command, we set this to 1
volatile uint8_t ackPackets = 0;


// Initial state of the CDC emulator
CdcState cdc_state = CDC_STATE_IDLE;
static unsigned long cdc_state_timestamp = 0;
static const unsigned long CDC_SEEK_TIMEOUT_MS = 1000;
static const unsigned long CD_SELECT_NEXTCD_GUARD_MS = 250;

static const char* cdc_state_to_string(CdcState state) {
  switch (state) {
    case CDC_STATE_IDLE: return "IDLE";
    case CDC_STATE_INIT_PLAY: return "INIT_PLAY";
    case CDC_STATE_ANNOUNCE_DISC: return "ANNOUNCE_DISC";
    case CDC_STATE_LEAD_IN: return "LEAD_IN";
    case CDC_STATE_PLAY: return "PLAY";
    case CDC_STATE_DISABLED: return "DISABLED";
    case CDC_STATE_SEEK_FORWARD: return "SEEK_FORWARD";
    case CDC_STATE_SEEK_REVERSE: return "SEEK_REVERSE";
    default: return "UNKNOWN";
  }
}

static void set_cdc_state(CdcState newState) {
  if (cdc_state == newState) {
    return;
  }
  cdc_state = newState;
  cdc_state_timestamp = millis();
  DEBUG_PRINT("[STATE] -> ");
  DEBUG_PRINTLN(cdc_state_to_string(newState));
}

static void update_cdc_state() {
  if (cdc_state == CDC_STATE_SEEK_FORWARD || cdc_state == CDC_STATE_SEEK_REVERSE) {
    if ((millis() - cdc_state_timestamp) >= CDC_SEEK_TIMEOUT_MS) {
      set_cdc_state(CDC_STATE_PLAY);
    }
  }
}

// =============================================================================
// FUNCTION: send_package
// =============================================================================
// Sends an 8-byte status packet to the radio via SPI.
//
// The VAG CDC protocol expects:
// - SPI at 62.5kHz, MSB first, Mode 1
// - 874µs delay between each byte
// - Packet format: CMD, CD_INV, TR_INV, 0xFF, 0xFF, MODE, STATE, END
//
// Arguments:
//   c0-c7: The 8 bytes to send
//
// Notes:
//   - Uses SPI.beginTransaction/endTransaction for proper bus control
//   - Each byte has a 874µs gap - this is critical timing!
//   - Radio expects this packet every ~50ms to maintain "connection"
//
// Example status packet when playing CD1 Track 1:
//   0x34, 0xBF^1=0xBE, 0xFF^1=0xFE, 0xFF, 0xFF, 0xFF, 0xCF, 0x3C
//   (0xBF ^ cd) inverts the CD byte, (0xFF ^ tr) inverts track byte
// =============================================================================
void send_package(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3, uint8_t c4, uint8_t c5, uint8_t c6, uint8_t c7) {
  // Configure SPI: 62.5kHz clock, MSB first, Mode 1 (clock idle low, sample on rising edge)

 if (ackPackets > 0) {
    c0 &= ~0x20;
    c7 &= ~0x20;
    ackPackets--;
  }

  SPI.beginTransaction(SPISettings(62500, MSBFIRST, SPI_MODE1));
  
  // Send each byte with precise 874µs delay between bytes
  // This timing is critical - radio expects exact spacing
  SPI.transfer(c0);
  delayMicroseconds(874);
  SPI.transfer(c1);
  delayMicroseconds(874);
  SPI.transfer(c2);
  delayMicroseconds(874);
  SPI.transfer(c3);
  delayMicroseconds(874);
  SPI.transfer(c4);
  delayMicroseconds(874);
  SPI.transfer(c5);
  delayMicroseconds(874);
  SPI.transfer(c6);
  delayMicroseconds(874);
  SPI.transfer(c7);
  
  // Release SPI bus
  SPI.endTransaction();
}

// =============================================================================
// FUNCTION: request_ack
// =============================================================================
// Sets the acknowledgment flag to indicate that the next 2 packets should have
// the ACK bit cleared. This is used to signal the radio that we've received a command and are
// processing it. The radio will show a visual acknowledgment (e.g. flashing CD number) when it receives a packet with the ACK bit cleared.
// The ACK bit is bit 5 (0x20) in the first and last byte of the packet. By clearing this bit in the next 2 packets, we can create a visible acknowledgment on the radio's display. 
// This mimics the behavior of the original AVR-based VWCDC implementations, which also used a similar ACK mechanism to provide feedback to the user.
// ==============================================================================

void request_ack() {
  ackPackets = 2;  // ACK through the next 2 packets
}

// =============================================================================
// FUNCTION: toBCD
// =============================================================================
// Converts a decimal value (0-99) to Binary-Coded Decimal (BCD) format.
// BCD encodes each decimal digit in 4 bits, so the value 45 would be 0x45 in BCD.
// Arguments:
//   val: Decimal value to convert (0-99)
// Returns:
//   BCD representation of the input value
// Notes:
//   - If the input value is greater than 99, it will be capped at 99 to fit in two BCD digits.
// ==============================================================================
static inline uint8_t toBCD(uint8_t val) {
  if (val > 99) val = 99;
  return ((val / 10) << 4) | (val % 10);
}

// =============================================================================
// FUNCTION: decode_command
// =============================================================================
// Validates and extracts the command byte from a raw 32-bit NEC-style command.
//
// VAG CDC command format (32 bits = 4 bytes):
//   Byte 0: 0x53 (CDC_PREFIX1) - Protocol identifier
//   Byte 1: 0x2C (CDC_PREFIX2) - Secondary identifier  
//   Byte 2: Command byte       - The actual button code
//   Byte 3: Inverse of byte 2  - Checksum (0xFF ^ command)
//
// Returns:
//   - Command byte if valid (checksum matches)
//   - 0 if invalid (wrong prefix or failed checksum)
//
// Validation steps:
//   1. First byte must be 0x53
//   2. Second byte must be 0x2C
//   3. Byte 3 must be inverse of Byte 2 (0xFF ^ byte2)
// =============================================================================
uint8_t decode_command(uint32_t raw_cmd) {
  // Extract each byte from the 32-bit command
  // Commands are stored MSB first, so we shift accordingly
  uint8_t byte0 = (raw_cmd >> 24) & 0xFF;  // First byte
  uint8_t byte1 = (raw_cmd >> 16) & 0xFF;  // Second byte
  uint8_t byte2 = (raw_cmd >> 8) & 0xFF;   // Command byte
  uint8_t byte3 = raw_cmd & 0xFF;          // Checksum byte
  
  // Validate prefix bytes
  if (byte0 != CDC_PREFIX1 || byte1 != CDC_PREFIX2) {
    return 0;  // Not a valid CDC command
  }
  
  // Validate checksum: byte3 should equal 0xFF ^ byte2
  if (byte3 != (0xFF ^ byte2)) {
    return 0;  // Checksum failed
  }
  
  // Command is valid - return the command byte
  return byte2;
}

// =============================================================================
// FUNCTION: rmt_decoder
// =============================================================================
// Decodes the raw RMT pulse data into a 32-bit command.
//
// The RMT peripheral captures each pulse as a pair of durations:
//   - duration0: How long the signal was at level0
//   - duration1: How long the signal was at level1
//
// For inverted NEC protocol (VAG uses inverted!):
//   - Signal is LOW when transmitting (not HIGH like standard NEC)
//   - Logic 0: ~600µs LOW + ~600µs HIGH = total ~1200µs
//   - Logic 1: ~600µs LOW + ~1700µs HIGH = total ~2300µs
//   - Start bit: 9000µs LOW + 4550µs HIGH = total ~13550µs
//
// The RMT clock is 80MHz / 80 = 1MHz = 1 tick per µs
// So durations are measured in microseconds.
//
// Arguments:
//   item: Pointer to RMT item data (contains pulse timings)
//   num_items: Number of items in the data
//   decoded_cmd: Pointer to store the decoded 32-bit command
//
// Returns: true if successfully decoded 32 bits, false otherwise
// =============================================================================

bool rmt_decoder(const rmt_item32_t* item, size_t num_items, uint32_t* decoded_cmd) {
  // Need at least 34 items (1 start + 32 data bits + 1 stop)
  if (num_items < 34) {
    return false;
  }
  
  uint32_t cmd = 0;
  int bit_count = 0;
  
  // Iterate through each RMT item (pulse pair)
  // Skip item 0 (start bit)
  for (int i = 1; i < num_items && bit_count < 32; i++) {
    uint32_t duration0 = item[i].duration0;  // HIGH duration
    uint32_t duration1 = item[i].duration1;  // LOW duration
    
    // Skip malformed items
    if (duration0 < 500) continue;
    
    // Check if this is a data bit (not start/stop)
    if (item[i].level0 != 1 || item[i].level1 != 0) {
      continue;
    }
    
    // Decode bit: 0 or 1
    // Put bits from MSB side (31 downward)
    uint8_t bit_value = (duration1 >= 1000) ? 1 : 0;
    if (bit_value) {
      cmd |= (1 << (31 - bit_count));  // 1 bit at MSB side
    }
    bit_count++;
  }
  
  // Successfully decoded all 32 bits?
  if (bit_count >= 32) {
    *decoded_cmd = cmd;
    
    // Debug: show all 4 bytes decoded
    #ifdef DEBUG
      uint8_t b0 = (cmd >> 24) & 0xFF;
      uint8_t b1 = (cmd >> 16) & 0xFF;
      uint8_t b2 = (cmd >> 8) & 0xFF;
      uint8_t b3 = cmd & 0xFF;
      DEBUG_PRINT("[DECODER] Bytes: 0x");
      DEBUG_PRINT_HEX(b0);
      DEBUG_PRINT(" 0x");
      DEBUG_PRINT_HEX(b1);
      DEBUG_PRINT(" 0x");
      DEBUG_PRINT_HEX(b2);
      DEBUG_PRINT(" 0x");
      DEBUG_PRINTLN_HEX(b3);
    #endif
    
    return true;
  }
  
  return false;
}


// =============================================================================
// FUNCTION: rmt_task
// =============================================================================
// FreeRTOS task that processes RMT data from the ring buffer.
//
// This task runs independently from the main loop:
// - Waits for RMT data to become available in the ring buffer
// - Extracts pulse timing data from the buffer
// - Decodes the raw pulses into a 32-bit command
// - Validates the command using decode_command()
// - Places valid commands into the queue for main loop processing
//
// This decoupled design ensures:
// - RMT peripheral isn't blocked by slow command processing
// - Main loop can process commands at its own pace
// - No dropped data when buttons are pressed rapidly
// =============================================================================
void rmt_task(void* arg) {
  (void) arg;
  
  size_t rx_size = 0;
  static int receive_count = 0;
  static int valid_count = 0;
  
  DEBUG_PRINTLN("[RMT TASK] Started, waiting for signals...");
  
  while (1) {
    rmt_item32_t* item = (rmt_item32_t*) xRingbufferReceive(rmt_ringbuf, &rx_size, 100);
    
    if (item) {
      receive_count++;
      uint32_t decoded_cmd = 0;
      
      // Try to decode the raw pulse data
      if (rmt_decoder(item, rx_size / 4, &decoded_cmd)) {
        valid_count++;
        uint8_t cmd = decode_command(decoded_cmd);
        
        // Only process valid commands after initialization is complete
        if (cmd != 0 && input_enabled) {
          // Send command to queue (non-blocking, 0 timeout)
          if (xQueueSend(cmd_queue, &cmd, 0) == pdTRUE) {
            DEBUG_PRINT("[RMT] Queued CMD: 0x");
            DEBUG_PRINTLN_HEX(cmd);
          }
        } else if (cmd == 0) {
          DEBUG_PRINT("[RMT] Bad checksum on: 0x");
          DEBUG_PRINTLN_HEX(decoded_cmd);
        }
      } else {
        DEBUG_PRINTLN("[RMT] Decoder failed - not enough bits?");
      }
      
      // Return item to ring buffer - CRITICAL for cleanup
      vRingbufferReturnItem(rmt_ringbuf, (void*) item);
    } else {
      // No data - print status every ~10 seconds
      static unsigned long last_status = 0;
      if (millis() - last_status > 10000) {
        DEBUG_PRINT("[RMT] Status: Received ");
        DEBUG_PRINT(receive_count);
        DEBUG_PRINT(" packets, ");
        DEBUG_PRINT(valid_count);
        DEBUG_PRINT(" valid, input_enabled=");
        DEBUG_PRINTLN(input_enabled ? "YES" : "NO");
        last_status = millis();
      }
    }
  }
  
  vTaskDelete(NULL);
}

// =============================================================================
// FUNCTION: setup_rmt_input
// =============================================================================
// Initializes the RMT peripheral for receiving button commands from the radio.
//
// Configuration details:
// - RMT Channel 0: Hardware channel 0 (also channel 1-7 available)
// - GPIO 4: Input pin connected to radio DATA OUT
// - Clock divider 80: 80MHz / 80 = 1MHz = 1 tick per µs
// - Idle threshold 12000: 12ms of idle signal ends a command
// - Filter enabled: Ignores noise on the input line
//
// The RMT peripheral will automatically:
// - Capture timing data when signal changes
// - Store data in the ring buffer
// - Signal our task when data is ready
// =============================================================================
void setup_rmt_input() {
  // Configure RMT channel 0 for receiver using legacy driver
  rmt_config_t rmt_cfg = {};
  rmt_cfg.channel = RMT_CHANNEL_0;
  rmt_cfg.gpio_num = (gpio_num_t)RADIO_OUT_PIN;
  rmt_cfg.clk_div = 80;                // 80MHz / 80 = 1MHz (1 tick = 1µs)
  rmt_cfg.mem_block_num = 1;           // Use 1 memory block (64 items)
  rmt_cfg.rmt_mode = RMT_MODE_RX;      // RX mode
  
  // RX configuration - enable filter to ignore noise
  rmt_cfg.rx_config.filter_en = true;
  rmt_cfg.rx_config.filter_ticks_thresh = 100;
  rmt_cfg.rx_config.idle_threshold = 12000;
  
  // Apply configuration
  rmt_config(&rmt_cfg);
  
  // Install RMT driver - creates ringbuffer automatically
  // Parameters: channel, rx buffer size, queue size
  rmt_driver_install(RMT_CHANNEL_0, 3000, 0);
  
  // Get ringbuffer handle from driver
  rmt_get_ringbuf_handle(RMT_CHANNEL_0, &rmt_ringbuf);
  
  // Start receiving
  rmt_rx_start(RMT_CHANNEL_0, true);
  
  // Create queue for decoded commands (8 slots for button mashing)
  cmd_queue = xQueueCreate(8, sizeof(uint8_t));
  
  DEBUG_PRINT("[RMT] input initialized on GPIO");
  DEBUG_PRINT(RADIO_OUT_PIN);
  DEBUG_PRINT(" | RX ringbuf: ");
  DEBUG_PRINT((rmt_ringbuf != NULL) ? "OK" : "FAIL");
  DEBUG_PRINT(" | Queue: ");
  DEBUG_PRINTLN((cmd_queue != NULL) ? "OK" : "FAIL");

  // Create the RMT processing task
  // Stack size: 2048 bytes, Priority: 5 (above normal)
  xTaskCreate(rmt_task, "rmt_decoder", 2048, NULL, 5, NULL);
}

// =============================================================================
// FUNCTION: process_command
// =============================================================================
// Handles decoded button commands from the radio.
//
// Maps CDC protocol commands to internal state changes:
// - CD selection buttons: Update current CD number
// - Play/Stop: Set playback mode
// - Next/Previous: Change track number
// - Seek buttons: Could trigger fast forward/rewind
// - Scan/Shuffle: Change playback mode
//
// In a full implementation, these state changes would be used to:
// - Control an external audio source (Bluetooth module, AUX input)
// - Update display on the radio (track/CD numbers)
// - Send commands to a BLE keyboard library for phone control
//
// Current behavior:
// - Just updates internal state variables
// - These are reflected in the status packets sent to radio
// =============================================================================
void process_command(uint8_t cmd) {
  // Visual feedback - LED toggles when command is processed
  digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  
  DEBUG_PRINT("[PROCESS] Executing CMD: 0x");
  DEBUG_PRINTLN_HEX(cmd);

  static unsigned long last_cd_select_time = 0;
  bool skip_ack = false;
  // Guard against rapid Next CD commands immediately after CD selection - some radios send a Next CD command right after selecting a CD, 
  // which can cause us to skip to the next CD unintentionally. To prevent this, we ignore any Next CD commands that occur within a short time window (e.g. 250ms) 
  // after a CD select command.
  if (cmd == CDC_NEXT_CD && (millis() - last_cd_select_time) < CD_SELECT_NEXTCD_GUARD_MS) { 
    DEBUG_PRINTLN("  -> Ignored Next CD after CD select");
    return;
  }

  switch (cmd) {
    // CD Selection: 6 buttons to select which "CD" is playing
    case CDC_CD1:
      cd = 1;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD1 selected");
      break;

    case CDC_CD2:
      cd = 2;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD2 selected");
      break;

    case CDC_CD3:
      cd = 3;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD3 selected");
      break;

    case CDC_CD4:
      cd = 4;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD4 selected");
      break;

    case CDC_CD5:
      cd = 5;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD5 selected");
      break;

    case CDC_CD6:
      cd = 6;
      tr = 1;
      last_cd_select_time = millis();
      DEBUG_PRINTLN("  -> CD6 selected");
      break;

    // Play commands
    case CDC_ENABLE_MK:
    case CDC_ENABLE:
      set_cdc_state(CDC_STATE_PLAY);
      playback_mode = CDC_FRAME_PLAYBACK_MODE_NORMAL;
      DEBUG_PRINTLN("  -> Enable / CDC active");
      break;

    // Next track
    case CDC_NEXT:
      tr++;
      if (tr > 99) tr = 1;
      DEBUG_PRINT("  -> Next: ");
      DEBUG_PRINTLN(tr);
      break;

    // Previous track
    case CDC_PREV:
      if (tr == 1) tr = 99;
      else tr--;
      DEBUG_PRINT("  -> Prev: ");
      DEBUG_PRINTLN(tr);
      break;

    case CDC_NEXT_CD:
      cd++;
      if (cd > cd_loaded) cd = 1;
      tr = 1;
      DEBUG_PRINT("  -> Next CD: ");
      DEBUG_PRINTLN(cd);
      break;

    case CDC_PREV_CD:
      if (cd == 1) cd = cd_loaded;
      else cd--;
      tr = 1;
      DEBUG_PRINT("  -> Prev CD: ");
      DEBUG_PRINTLN(cd);
      break;

    // Seek buttons
    case CDC_SEEK_FWD:
      set_cdc_state(CDC_STATE_SEEK_FORWARD);
      DEBUG_PRINTLN("  -> Seek FWD");
      break;

    case CDC_SEEK_RWD:
      set_cdc_state(CDC_STATE_SEEK_REVERSE);
      DEBUG_PRINTLN("  -> Seek RWD");
      break;

    // Mode buttons
    case CDC_SCAN:
      set_cdc_state(CDC_STATE_PLAY);
      playback_mode = CDC_FRAME_PLAYBACK_MODE_SCAN;
      DEBUG_PRINTLN("  -> Scan");
      break;

    case CDC_MIX_CD:
      set_cdc_state(CDC_STATE_PLAY);
      playback_mode = CDC_FRAME_PLAYBACK_MODE_SHUFFLE;
      DEBUG_PRINTLN("  -> Shuffle");
      break;

    case CDC_DISABLE:
      set_cdc_state(CDC_STATE_DISABLED);
      DEBUG_PRINTLN("  -> Disable / CDC idle");
      break;

    // End command marker - ignore silently
    case CDC_CHANGE_CD:
      DEBUG_PRINTLN("  -> [Ignored] Repeat/service frame");
      skip_ack = true;  // Don't ACK this command 
      break;

    // Power-on signal from radio - re-run setup to reset state and ensure we're in sync with radio.
    case CDC_POWER_ON_CD:
      DEBUG_PRINTLN("  -> Power-on signal from radio");
      setup();  // Re-run setup to reset state
      break;

    // Other commands - ignore (may be radio-specific packets)
    default:
      break;
  }

  if (!skip_ack) {
    request_ack();
  }
}

// =============================================================================
// FUNCTION: send_cdc_state_packet
// =============================================================================
// Sends a status packet to the radio based on the current state of the CD changer.
//
// This function translates our internal state (CD number, track number, playback mode, and CDC state) into the appropriate byte values for the SPI packet sent to the radio.
// Description of arguments:
// - disc: Current CD number (1-6)
// - track: Current track number (1-99)
// - playbackModeByte: The mode byte to send (e.g. normal, announce, scan, shuffle)
// - state: The current CDC state (idle, play, seek, etc.)
// 
// =============================================================================
void send_cdc_state_packet(uint8_t disc, uint8_t track, uint8_t playbackModeByte, CdcState state) {

  if (disc < 1) disc = 1;
  if (disc > cd_loaded) disc = cd_loaded;

  if (track < 1) track = 1;
  if (track > 99) track = 99;

  uint8_t trackBCD = toBCD(track);

  switch (state) {

    case CDC_STATE_IDLE:
    case CDC_STATE_DISABLED:
      // Idle / presence:
      // 74 BE FE FF FF FF 8F 7C
      send_package(
        CDC_FRAME_IDLE, 
        (0xBF - disc), 
        (0xFF - trackBCD), 
        0xFF, 
        0xFF, 
        playbackModeByte, 
        CDC_FRAME_STATE_IDLE, 
        CDC_FRAME_IDLE_END
      );
      break;

    case CDC_STATE_INIT_PLAY:
      // Init play:
      // 34 BE FE FF FF FF EF 3C
      send_package(
        CDC_FRAME_STATUS, 
        (0xBF - disc), 
        (0xFF - trackBCD), 
        0xFF, 
        0xFF,
        playbackModeByte,
        CDC_FRAME_STATE_INIT_PLAY,
        CDC_FRAME_STATUS_END
      );
      break;
    
     case CDC_STATE_ANNOUNCE_DISC:
      // Announce current disc loaded:
      // CD1: 34 2E 66 66 A6 B7 FF 3C
      // CD2: 34 2D 66 66 A6 B7 FF 3C
      send_package(
        CDC_FRAME_STATUS,
        (0x2F - disc),  // 0x2F - disc gives 0x2E for CD1, 0x2D for CD2, etc. 
        0x66,                 // 0xFF - 0x99 = 99 tracks
        0x66,                 // 0xFF - 0x99 = 99 minutes
        0xA6,                 // 0xFF - 0x59 = 59 seconds
        playbackModeByte,
        CDC_FRAME_STATE_ANNOUNCE,
        CDC_FRAME_STATUS_END
      );
      break;


    case CDC_STATE_LEAD_IN:
      // Play lead-in:
      // 34 BE FE FF FF FF AE 3C
      send_package(
        CDC_FRAME_STATUS,
        (0xBF - disc), 
        (0xFF - trackBCD),
        0xFF,
        0xFF,
        playbackModeByte,
        CDC_FRAME_STATE_LEAD_IN,
        CDC_FRAME_STATUS_END
      );
      break;

    case CDC_STATE_PLAY:
      // Normal play:
      // 34 BE FE FF FF FF CF 3C
      send_package(
        CDC_FRAME_STATUS,
        (0xBF - disc),
        (0xFF - trackBCD),
        0xFF,
        0xFF,
        playbackModeByte,
        CDC_FRAME_STATE_PLAY,
        CDC_FRAME_STATUS_END
      );
      break;

    case CDC_STATE_SEEK_FORWARD:
    case CDC_STATE_SEEK_REVERSE:
      // Seek mode - this is a guess based on observed behavior, may need adjustment
      send_package(
        CDC_FRAME_STATUS,
        (0xBF - disc),
        (0xFF - trackBCD),
        0xFF,
        0xFF,
        playbackModeByte,
        CDC_FRAME_STATE_PLAY,
        CDC_FRAME_STATUS_END
      );
      break;

    default:
      // Fallback: send idle packet
      send_package(
        CDC_FRAME_IDLE,
        (0xBF - disc),
        (0xFF - trackBCD),
        0xFF,
        0xFF,
        playbackModeByte,
        CDC_FRAME_STATE_IDLE,
        CDC_FRAME_IDLE_END
      );
      break;
  }
}

// =============================================================================
// FUNCTION: setup
// =============================================================================
// Main initialization function - runs once at power-on/reset.
//
// Initialization sequence:
// 1. Set default state (CD1, Track1, Play mode)
// 2. Start debug serial if enabled
// 3. Wait 1 second for radio to power up
// 4. Initialize SPI bus (but don't start sending yet)
// 5. Send initialization sequence to radio:
//    - Idle packet: Tells radio we're connected but not playing
//    - Load disc packet: Tells radio a disc is inserted
//    - Idle packet: Back to idle state
//    This sequence is required for the radio to recognize us as a CDC
// 6. Initialize RMT for receiving button commands
// 7. Wait 500ms more
// 8. Enable input processing
//
// The delay between init packets is critical:
// - 10ms after first idle: allows radio to process
// - 100ms after load disc: longer time for disc loading animation
// - 10ms after final idle: allows radio to finalize initialization
// =============================================================================
void setup() {
  // Initialize default state
  cd = 1;
  tr = 1;
  playback_mode = CDC_FRAME_PLAYBACK_MODE_NORMAL;
  cdc_state = CDC_STATE_IDLE;

  // LED pin for status indication
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // LED on during init

#ifdef DEBUG
  // Start serial for debugging
  Serial.begin(9600);
#endif

  DEBUG_PRINTLN("VWCDC_BM83 FW 1.2 starting...");

  // Wait for radio to power on and stabilize
  delay(1000);

  // Initialize SPI bus
  SPI.begin(SCK, MISO, MOSI, SS);

  // Standard VAG CDC initialization sequence
  // All packets sent at 50ms intervals as per protocol
  
  // PHASE 1: Idle state - tell radio we exist 
  DEBUG_PRINTLN("[SETUP] Phase 1: Sending idle packets (presence)");
  
  for(int i = 0; i < 20; i++) {
    send_cdc_state_packet( 1, 1, CDC_FRAME_PLAYBACK_MODE_NORMAL, CDC_STATE_IDLE);
    delayMicroseconds(50000);
  }

  // PHASE 2:  Send "load disc" packet - show which disc is "loaded" in the radio's display. 
  DEBUG_PRINTLN("[SETUP] Phase 2: Sending load discs packets");
  for (int i = 1; i <= cd_loaded; i++) {
    // Announce CD1 loaded 99 tracks
    send_cdc_state_packet(i, 99, CDC_FRAME_PLAYBACK_MODE_ANNOUNCE, CDC_STATE_ANNOUNCE_DISC);
    delayMicroseconds(50000);
    // Current selected disc is CD1, init-play state
    send_cdc_state_packet(1, 1, CDC_FRAME_PLAYBACK_MODE_NORMAL, CDC_STATE_INIT_PLAY);
    delayMicroseconds(50000);
}
  
  // PHASE 3: Init Play Lead-in - radio shows CD1, Track 1, but not yet playing. This is the final step before we start sending actual play packets in the main loop. 
  DEBUG_PRINTLN("[SETUP] Phase 3: Sending play lead-in packets");
  cdc_state = CDC_STATE_LEAD_IN;
  for(int i = 0; i < 10; i++) {
    // Announce CD1 loaded 99 tracks
    send_cdc_state_packet(1, 99, CDC_FRAME_PLAYBACK_MODE_ANNOUNCE, CDC_STATE_ANNOUNCE_DISC);
    delayMicroseconds(50000);

    // CD1 Track1 lead-in
    send_cdc_state_packet(1, 1, CDC_FRAME_PLAYBACK_MODE_NORMAL, CDC_STATE_LEAD_IN);
    delayMicroseconds(50000);
  }

  // Initialize RMT for receiving button commands
  setup_rmt_input();

  // Wait for RMT task to start and stabilize
  delay(50);
  // Finalize initialization - now start sending normal play packets in the main loop
  set_cdc_state(CDC_STATE_PLAY);
  
  // Now enable input processing
  input_enabled = true;
  digitalWrite(LED_PIN, LOW);  // LED off - ready for normal operation
  DEBUG_PRINTLN("[SETUP] Init sequence complete");
}

// =============================================================================
// FUNCTION: loop
// =============================================================================
// Main program loop - runs continuously after setup().
//
// Two main tasks:
// 1. Send status packet to radio every 50ms
//    - Keeps the radio thinking we're still connected
//    - Shows current CD/track/mode on radio display
//    
// 2. Check for incoming button commands
//    - Non-blocking check of command queue
//    - Process any commands received from radio
//
// The 50ms interval is important:
// - Too fast: Wastes CPU, may overwhelm radio
// - Too slow: Radio may think CDC disconnected, disable AUX
// - 50ms = 20 packets/second = responsive but not excessive
// =============================================================================
void loop() {
  // Send status packet every 50ms
  if ((millis() - prevMillis) > 50) {
    // Build status packet with current state
    send_cdc_state_packet(cd, tr, playback_mode, cdc_state);
    prevMillis = millis();
  }
  
  // Update state machine timers and transitions
  update_cdc_state();

  // Check for any button commands from radio
  // xQueueReceive with 0 timeout returns immediately if queue is empty
  uint8_t cmd;
  if (xQueueReceive(cmd_queue, &cmd, 0) == pdTRUE) {
    process_command(cmd);
  }
}

