# 16 MB QIO 二级引导 / 16 MB QIO second-stage bootloader

本目录是 N16R8（16 MB flash + 8 MB PSRAM）固件所用的 ESP-IDF v5.3.1 引导工程。固件包里的 `bootloader-16m-qio.bin` 与 `partition-table-16m.bin` 由它生成。  
This is the ESP-IDF v5.3.1 bootloader project for the N16R8 board (16 MB flash + 8 MB PSRAM). It produces `bootloader-16m-qio.bin` and `partition-table-16m.bin` in the firmware package.

## 为什么需要新引导 / Why a new bootloader

板子运行时实际使用的 flash 模式由**二级引导**决定，而不是应用镜像头或 NuttX 的 `CONFIG_ESP32S3_FLASH_MODE_*`。  
The flash mode actually used at runtime is set by the **second-stage bootloader**, not by the application image header or NuttX's `CONFIG_ESP32S3_FLASH_MODE_*`.

| 引导<br>Bootloader | 应用<br>App | EKF 平均<br>EKF average | dt | IMU 丢失<br>IMU missed |
|---|---|---:|---:|---:|
| 旧 fork 引导（ESP-IDF v5.0，运行期 QIO）<br>Old fork bootloader (ESP-IDF v5.0, runtime QIO) | 旧 sensors 镜像<br>Old sensors image | 2666.51 µs | 0.0097 s | 0 |
| IDF 5.3.1 默认构建（DOUT）<br>IDF 5.3.1 built with defaults (DOUT) | 旧 sensors 镜像<br>Old sensors image | 5235.15 µs | 0.0117 s | 100 |
| IDF 5.3.1 **运行期 QIO**（本目录）<br>IDF 5.3.1 **runtime QIO** (this project) | 旧 sensors 镜像<br>Old sensors image | 2664.44 µs | 0.0099 s | 1 |

默认 `sdkconfig.defaults` 里的 `CONFIG_ESPTOOLPY_FLASHMODE_DOUT` 只用于镜像头，按它构建出的引导会把运行期 flash 留在 DOUT，整机约慢一倍。实际使用的 `sdkconfig.reference` 打开了引导运行期 QIO（`CONFIG_FLASHMODE_QIO=y`），同时镜像头字符串仍是 `dio`，让 ROM 以最保守方式加载。  
The `CONFIG_ESPTOOLPY_FLASHMODE_DOUT` in the initial `sdkconfig.defaults` only describes the image header; a bootloader built from it leaves the runtime flash in DOUT, which roughly halves throughput. The `sdkconfig.reference` actually used enables bootloader runtime QIO (`CONFIG_FLASHMODE_QIO=y`) while the image-header string stays `dio`, so the ROM loads it in the most conservative mode.

关键配置（`sdkconfig.reference` 中已包含）：`CONFIG_IDF_TARGET="esp32s3"`、`CONFIG_ESPTOOLPY_FLASHMODE_QIO=y`、`CONFIG_ESPTOOLPY_FLASHMODE="dio"`、`CONFIG_ESPTOOLPY_FLASHFREQ_80M=y`、`CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`、`CONFIG_FLASHMODE_QIO=y`。  
Key settings already present in `sdkconfig.reference`: `CONFIG_IDF_TARGET="esp32s3"`, `CONFIG_ESPTOOLPY_FLASHMODE_QIO=y`, `CONFIG_ESPTOOLPY_FLASHMODE="dio"`, `CONFIG_ESPTOOLPY_FLASHFREQ_80M=y`, `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`, `CONFIG_FLASHMODE_QIO=y`.

## 构建 / Build

需要 ESP-IDF v5.3.1（本包二进制为 `v5.3.1-1-gcc3203dc4f`）。  
Requires ESP-IDF v5.3.1 (the shipped binary is `v5.3.1-1-gcc3203dc4f`).

```sh
cd bootloader-16mb
idf.py set-target esp32s3
cp sdkconfig.reference sdkconfig
idf.py build
# 只取二级引导 / take only the second-stage bootloader
cp build/bootloader/bootloader.bin ../bootloader-16m-qio.bin
# 分区表由 CSV 生成（16 MB 布局）/ generate the partition table from the CSV (16 MB layout)
python3 "$IDF_PATH/components/partition_table/gen_esp32part.py" \
  --flash-size 16MB partitions-16m.csv ../partition-table-16m.bin
```

`build/partition_table/partition-table.bin` 是 IDF 默认的单应用分区表，**不要使用**；16 MB 分区表必须由 `partitions-16m.csv` 生成。用上面的命令重新生成的分区表与固件包内文件逐字节一致（SHA-256 `38e169fd…`）。  
`build/partition_table/partition-table.bin` is IDF's default single-app table and **must not be used**; the 16 MB table comes from `partitions-16m.csv`. Regenerating it with the command above reproduces the shipped file byte for byte (SHA-256 `38e169fd…`).

`main/main.c` 只是一个空 `app_main`：本工程只借用 IDF 的二级引导构建流程，应用本身由 PX4/NuttX 提供。  
`main/main.c` is an empty `app_main` stub: this project only uses IDF's second-stage bootloader build; the application comes from PX4/NuttX.

## 产物与校验 / Outputs and checks

| 文件<br>File | 大小<br>Size | SHA-256 | 说明<br>Notes |
|---|---:|---|---|
| `bootloader-16m-qio.bin` | 22,544 B | `434a975a2b70250758c3f69f2a71485c905e8e9c733df5bbd2c1906ef1d97f20` | 4 段，入口 `0x403c893c`，镜像头 DIO / 80 MHz / 16 MB（`esptool image-info`）。<br>4 segments, entry `0x403c893c`, header DIO / 80 MHz / 16 MB. |
| `partition-table-16m.bin` | 3,072 B | `38e169fd2af443388b72140c47e1ba8120e25a7351ba9dc11dcb317737685691` | `nvs 0x9000/24K`、`phy_init 0xF000/4K`、`factory 0x10000/4M`、`params 0x410000/256K`、`storage 0x450000/0xBB0000`。 |
| 默认 DOUT 引导（已弃用）<br>Default DOUT build (rejected) | 21,088 B | `404dc26e…` | 运行期 DOUT，EKF 5.24 ms、100 次 IMU 丢失；不随包发布。<br>Runtime DOUT, 5.24 ms EKF and 100 missed IMU events; not shipped. |

上电引导日志应出现以下三行，才算运行期 QIO 生效：  
The boot log must show these three lines for runtime QIO to be active:

```
I (35) qio_mode: Enabling default flash chip QIO
I (45) boot.esp32s3: SPI Mode       : QIO
I (50) boot.esp32s3: SPI Flash Size : 16MB
```

重新构建的引导会嵌入新的编译时间字符串，字节哈希与发布文件不同；功能核对以上面的日志三行、`esptool image-info` 和实板 EKF 时间（约 2.67 ms）为准。  
A rebuilt bootloader embeds a new compile-time string, so its byte hash differs from the shipped file; check the three log lines above, `esptool image-info`, and the on-board EKF time (~2.67 ms) instead.
