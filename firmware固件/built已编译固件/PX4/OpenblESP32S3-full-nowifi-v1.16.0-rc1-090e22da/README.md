# OpenblESP32S3 PX4 full no-WiFi

[中文说明](README_zh.md) · [Effective sources and build lock](../../../src编译源代码资料/PX4/full-nowifi/README.md)

For ESP32-S3 N16R8 (16 MiB flash, 8 MiB PSRAM). The firmware includes dual-core SMP, sensors and EKF2, flight control and PWM, two I²C buses with magnetometer probing, BAT1 voltage, USB MAVLink and LittleFS parameter storage. The compiled parameter table has 1,411 entries.

## Flash the kit

Release tag `px4-full-nowifi-v1.16.0-rc1`, asset `OpenblESP32S3-px4-full-nowifi-v1.16.0-rc1.zip`. Extract the ZIP and run `sha256sum -c SHA256SUMS` to verify its contents. Select one kit and use all four images from that kit.

| Address | File | Size | SHA-256 |
|---|---|---:|---|
| `0x0` | `bootloader-16m-qio.bin` | 22,544 B | `434a975a2b70250758c3f69f2a71485c905e8e9c733df5bbd2c1906ef1d97f20` |
| `0x8000` | `partition-table-16m.bin` | 3,072 B | `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691` |
| `0x10000` | `openbl_esp32s3_nowifi.bin` | 1,347,936 B | `7d631c5169cf0223802e4d6f20c519b1855bce85596dabb97ac716a9ab4e6f7d` |
| `0x410000` | `params-empty-native.bin` | 262,144 B | `19cb8ed91992f660aae91455759e897a37f0f81748b3f467714f57b2c02222fa` |

A full-chip erase clears saved parameters, calibration and WiFi settings. Back up any settings you need before flashing. After the erase, `params-empty-native.bin` supplies the LittleFS parameter volume. PX4 saves parameters to `/mnt/params/params.txt`.

Replace `COMx` with the board's serial port. This esptool 4.x command erases the entire chip, writes and verifies all four files at their listed offsets, and keeps the original image headers.

```sh
python -m esptool --chip esp32s3 --port COMx write_flash --erase-all --flash_mode keep --flash_freq keep --flash_size keep 0x0 bootloader-16m-qio.bin 0x8000 partition-table-16m.bin 0x10000 openbl_esp32s3_nowifi.bin 0x410000 params-empty-native.bin
```

Power-cycle after flashing over USB-JTAG, then connect in QGroundControl. [Flash layout](flash-layout.json) · [Component checksums](SHA256SUMS)

## QGroundControl and serial ports

Select the board's USB serial port under **Comm Links** in QGC. USB carries MAVLink at boot. Open **Analyze Tools → MAVLink Console** when you need the command line.

| Port | Board TX / RX | Configuration |
|---|---|---|
| TEL1 (UART2) | GPIO21 / GPIO12 | `MAV_x_CONFIG=101`, `SER_TEL1_BAUD` defaults to 115200 |
| TEL2 (UART0) | GPIO43 / GPIO44 | `MAV_x_CONFIG=102`, `SER_TEL2_BAUD` defaults to 115200 |
| GPS1 (UART1) | GPIO17 / GPIO18 | `GPS_1_CONFIG=201` runs GPS at the baud rate set by `SER_GPS1_BAUD` |

Use `x` of 0, 1 or 2. Save the serial settings and reboot. GPIO2 is the battery ADC input.

The no-WiFi build disables WiFi and the NuttX network stack. The retained `WIFI_*` parameters have no effect in this build.

## BAT1 voltage calibration and IMU

| Parameter | Default | Purpose |
|---|---:|---|
| `BAT1_V_DIV` | 11.0 | GPIO2 voltage divider ratio, range 1–30 |
| `BAT1_V_OFFSET` | 0 V | Offset added after scaling to pack voltage, range −5 to +5 V |
| `IMU_GYRO_RATEMAX` | 50 Hz | Gyro publication limit |
| `IMU_INTEG_RATE` | 50 Hz | IMU integration rate target |
| `EKF2_PREDICT_US` | 20000 µs | EKF2 prediction interval |

Pack voltage (V) = ADC pin voltage (mV) × 0.001 × `BAT1_V_DIV` + `BAT1_V_OFFSET`. Use `openbl_battery status` in the MAVLink Console to read the pin millivolts. Measure pack voltage with a multimeter, subtract the configured offset and divide by the pin voltage (V) to calculate `BAT1_V_DIV`. The firmware refreshes these parameters every second. Current and remaining charge are reported as unknown.

The eight BAT1 parameters are retained and the 12 `BAT2_*` / `BAT3_*` parameters are removed. The 50 Hz IMU settings govern the publication limit and integration target. The driver configuration governs raw sampling.

## Verification

- Static checks passed for the application, ELF, ROMFS, parameter table and 50 Hz boot defaults. [Image verification](evidence/IMAGE-VERIFIED.json) · [BAT1 verification](evidence/BAT1-VERIFIED.json)
- The application was built at `Dec  2 2026 11:40:22`. Hardware boot, serial links, parameter persistence, battery telemetry, actuators and flight remain pending.
