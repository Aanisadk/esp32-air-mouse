# ESP32 Wireless Air Mouse

![Gold motion trace beside the project title](assets/gold-wave.gif)

Control your computer by turning your wrist. This handheld Bluetooth mouse pairs an ESP32 with an MPU-6500 gyroscope for pointer movement. Four buttons let you click, drag and scroll, and a red LED shows pairing and button activity. The portable design uses a 9 V battery and a 5 V buck converter.

[Arduino sketch](AirMouse6500/AirMouse6500.ino) · [Full-size wiring diagram](assets/wiring-9v.png)

![Pin-to-pin wiring from the battery through the converter, gyro, switches and LED](assets/wiring-9v.png)

## Build status

The prototype returned chip ID `0x70` at I²C address `0x68` on four consecutive reads. This sketch targets that MPU-6500-compatible response, even if the breakout is printed “MPU-6050”. The firmware compiled and flashed successfully to a classic ESP32 on Windows. Bluetooth pairing, cursor movement and runtime on the proposed 9 V supply still need physical verification.

## Parts

| Quantity | Part | Selection detail |
|---|---|---|
| 1 | ESP-WROOM-32 USB DevKit | Classic ESP32 with Bluetooth LE |
| 1 | MPU-6500-compatible gyro breakout | 3.3 V-compatible breakout, WHO_AM_I = 0x70 |
| 4 | Normally open tactile push buttons | One each for left, right, up and down |
| 1 each | Red LED and 220 Ω resistor | Connection and button indicator |
| 1 each | 9 V PP3 battery and snap clip | Red positive lead, black negative lead |
| 1 | Fixed 5 V DC-DC buck converter with USB output | Input range must include 9 V. Choose at least a 1 A output rating. |
| 1 | Short USB cable matching the board | A data-capable cable also serves for uploading |
| As needed | Mini breadboard, jumpers and a case | Secure the gyro to the grip so it follows the wrist |

## Wire the power

Disconnect the battery while making connections. Clip red goes to buck **IN+**, clip black to **IN−**. Connect the battery and measure the converter output before attaching the ESP32. Once confirmed at approximately 5 V, disconnect power, plug the buck USB output into the DevKit USB socket and reconnect the battery. Keep 9 V away from the ESP32 pins. For uploading, disconnect the buck USB cable and use the laptop USB cable as the sole supply.

## Wire the controls

Use the labels printed on the board. On this DevKit, D21 is GPIO21 in software. Tie the gyro, button returns and LED cathode to ESP32 ground.

| ESP32 end | Other end | Use |
|---|---|---|
| 3V3 | Gyro VCC | Sensor supply |
| GND | Gyro GND | Common ground |
| D22 | Gyro SCL | I²C clock |
| D21 | Gyro SDA | I²C data |
| D25 | Left button, contact 1 | Contact 2 → GND |
| D26 | Right button, contact 1 | Contact 2 → GND |
| D27 | Scroll-up button, contact 1 | Contact 2 → GND |
| D33 | Scroll-down button, contact 1 | Contact 2 → GND |
| D23 | 220 Ω resistor → red LED long leg (+) | LED short leg → GND |

Use two button contacts that connect only while pressed. The sketch enables internal pull-ups. On a standard mini breadboard, holes A–E in one numbered row share a contact. F–J form a separate group. When two parts must connect, place their leads in different holes of the same group. Each gyro pin needs its own group.

## Install and upload on Windows

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software/). Connect the ESP32 to the computer with a USB **data** cable.
2. Open **File → Preferences → Additional boards manager URLs**. Add the following URL on its own line and click **OK**.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

3. Open **Tools → Board → Boards Manager**. Install **esp32 by Espressif Systems**, version **2.0.17**. Select **Tools → Board → esp32 → ESP32 Dev Module**.
4. Download **Source code (zip)** from [T-vK ESP32 BLE Mouse v0.3.1](https://github.com/T-vK/ESP32-BLE-Mouse/releases/tag/0.3.1). In the IDE choose **Sketch → Include Library → Add .ZIP Library…** and select that ZIP.

   **Why this library?** It lets the ESP32 pair with a computer as a standard Bluetooth Low Energy mouse (HID), so the computer can use its built-in mouse support. The sketch reads wrist rotation from the gyro using `Wire` and calculates how far the pointer should move. It then calls `mouse.move(dx, dy)` to send that movement over Bluetooth. `mouse.press()` and `mouse.release()` handle clicks and dragging, and the wheel argument in `mouse.move(0, 0, wheel)` sends scrolling. Version 0.3.1 is pinned so you can reproduce the build with ESP32 board package 2.0.17.

5. Download this repository using **Code → Download ZIP** and extract it. Choose **File → Open → AirMouse6500 → AirMouse6500.ino**.
6. Choose **Tools → Port**. Select the port that appears when the board is plugged in. The prototype used **COM7**. Windows assigns the actual number. If no port appears, try a known data cable, then look in **Device Manager → Ports (COM & LPT)** or **Other devices**. If the USB bridge lacks a driver, match its marking to the manufacturer's driver: [Silicon Labs CP210x](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers) or [WCH CH340/CH341](https://www.wch-ic.com/downloads/CH341SER_EXE.html). A working COM port already has a usable driver.
7. Click **✓ Verify**, then **→ Upload**. Wait for **Done uploading**. Open **Tools → Serial Monitor**, select **115200 baud**, place the sensor still on a table and tap **EN/Reset** once.

Expected sketch output:

```text
Gyro ID 0x70 found. Keep still for three seconds.
Ready. Pair DIY Air Mouse.
```

## Pair and use

Open **Windows Settings → Bluetooth & devices → Add device → Bluetooth → DIY Air Mouse**. With buttons released, the red LED lights for one second on connection. Rotate the flat gyro like a remote, with the X axis pointing forward. Turn left/right to move horizontally and tip the front up/down to move vertically. Hold left and move to drag. Tap a scroll button for one step or hold it to repeat. The LED also lights while any button is pressed.

After a successful USB-powered test, use the buck supply for portable operation. Keep the gyro still for the first three seconds after each power-up.

## Troubleshooting

| Observation | Check |
|---|---|
| Device at 0x68 returns ID 0x70 | Matches this sketch. A silent 0x69 is expected for this build. |
| ID 0x68 or a different value | Identify the actual chip and use its driver. Address and chip ID are separate values. |
| No reply or ID 0x00 | Check 3V3, common ground, soldered header pins, D21 → SDA and D22 → SCL. |
| Buttons work but cursor drifts | Reset with the gyro motionless. Secure it to the case. Adjust sensitivity or deadZone in the sketch if needed. |
| Board resets only on battery | Check the battery under load and the buck output. A small PP3 can sag as it discharges. The converter's current rating does not determine battery runtime. |

[Espressif installation guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html) · [DevKit power options](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)
