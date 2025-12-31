# BLE ANCS Haptic Notification

Receive iOS notifications on your Adafruit Feather nRF52832 and trigger haptic feedback via a DRV2605 motor driver.

## Hardware Required

- **Adafruit Feather nRF52832**
- **DRV2605 Haptic Driver** (e.g., Adafruit DRV2605L breakout)
- **ERM or LRA motor** connected to DRV2605
- **iPhone** running iOS 8+

## Wiring

Connect the DRV2605 to the Feather nRF52832:

| DRV2605 | Feather nRF52832 |
|---------|------------------|
| VIN     | 3.3V             |
| GND     | GND              |
| SDA     | SDA              |
| SCL     | SCL              |

## Build & Flash with PlatformIO

### 1. Install PlatformIO

```bash
# Using pip
pip install platformio

# Or via VS Code: Install "PlatformIO IDE" extension
```

### 2. Build

```bash
cd arduino/ble_ancs_haptic
pio run
```

### 3. Upload

```bash
pio run --target upload
```

### 4. Monitor Serial Output

```bash
pio device monitor
```

### One-liner: Build + Upload + Monitor

```bash
pio run --target upload && pio device monitor
```

## First-Time Bootloader Update (If Needed)

If upload fails, you may need to update the bootloader:

1. Double-click the **RESET** button quickly
2. A drive called **FTHR832BOOT** should appear
3. Download the latest `.uf2` bootloader from [Adafruit's releases](https://github.com/adafruit/Adafruit_nRF52_Bootloader/releases)
4. Drag the `.uf2` file to the FTHR832BOOT drive

## Usage

1. Flash the firmware (see above)
2. On your **iPhone**, go to **Settings → Bluetooth**
3. Find and pair with **"nRF52_ANCS"**
4. When prompted, allow notifications

The motor will buzz when you receive notifications!

## Configuration

Edit `src/main.cpp`:

```cpp
#define DEVICE_NAME       "nRF52_ANCS"   // BLE name shown on iPhone
#define HAPTIC_EFFECT     16             // Effect for notifications (1-123)
#define HAPTIC_EFFECT_CALL 47            // Effect for incoming calls
#define AUTO_REJECT_CALLS false          // Set true to auto-reject calls
```

### Haptic Effects

The DRV2605 has 123 built-in waveforms. Some good ones:

| Effect | Description |
|--------|-------------|
| 1      | Strong Click |
| 14     | Strong Buzz |
| 16     | Alert 750ms |
| 47     | Buzz 1 |
| 52     | Pulsing Strong |
| 64     | Transition Ramp Up |

See the [DRV2605 datasheet](https://www.ti.com/lit/ds/symlink/drv2605.pdf) Table 11.2 for all effects.

## Project Structure

```
ble_ancs_haptic/
├── platformio.ini    # Build configuration
├── src/
│   └── main.cpp      # Main application code
└── README.md
```

## Troubleshooting

### "DRV2605 not found on I2C"
- Check wiring (SDA→SDA, SCL→SCL)
- Ensure DRV2605 has power (VIN→3.3V)

### iPhone doesn't show notifications
- Go to iPhone **Settings → Bluetooth → [device] → (i)** 
- Enable "Share System Notifications"
- Try forgetting and re-pairing

### Upload fails
- Double-click RESET to enter bootloader mode
- Update bootloader if needed (see above)
- Try a different USB cable (some are charge-only)

### PlatformIO can't find the board
```bash
# List connected devices
pio device list
```

## License

MIT
