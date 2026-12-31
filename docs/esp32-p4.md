# labelbee on the Waveshare ESP32-P4-Module-DEV-KIT

The [ESP32-P4-Module-DEV-KIT](https://docs.waveshare.com/ESP32-P4-Module-DEV-KIT) needs no soldering:
it has USB-A sockets for the printer, Ethernet, and an ESP32-C6 for WiFi.

**Status: tried on a board with chip revision v3.2: printing, Ethernet, WiFi and updating over
both work.**

## Setting up

1. The chip must be revision v3.1 or newer; the bootloader refuses to start the firmware on older ones.
2. Set the board's HOST/DEVICE jumper so that the USB port goes to the USB-A sockets. If the log
   shows no "device connected" line after the printer is plugged in, try the other position.
3. Connect the printer to any of the four USB-A sockets and, if you like, a network cable.
4. Build and flash over the USB-C socket marked "UART", which also carries the serial console:

   ```sh
   PLATFORMIO_CORE_DIR=~/.platformio-p4 pio run -e labelbee-p4 -t upload
   ```

   PlatformIO's own platform has no ESP32-P4 yet, so this environment uses the community fork
   [pioarduino](https://github.com/pioarduino/platform-espressif32), with ESP-IDF 5.5. Give it a
   PlatformIO folder of its own, as above: in a shared one it replaces packages of the ESP32-S3
   build, which then fails with `No module named 'intelhex'`.

Then open `http://labelbee.local/`, over the cable at once or over WiFi as in the
[README](../README.md#first-start).

## Differences from the ESP32-S3

| | ESP32-S3 | ESP32-P4 board |
|---|---|---|
| Printer's 5 V | through the relay | straight from the board, always on |
| Network | WiFi | Ethernet (DHCP) and WiFi |
| Roaming between access points (802.11k/v) | yes | no |
| USB host | full speed | high speed port held at full speed |
| Partition table | at 0x8000 | at 0x10000, the bootloader is larger |

**Printer power.** No GPIO is known to switch the 5 V of the board's USB-A sockets. The settings
page therefore has no power switch, and a printer that hangs has to be unplugged. For the same
behaviour as on the ESP32-S3, put a relay into the 5 V wire of the printer's USB cable (never into
GND, see [wiring.md](wiring.md)), its input on GPIO20 (header pin 13), and set `PIN_RELAY` in
`src/board.h`.

**Full speed.** The sockets are behind a high speed hub, the printer is a full speed device, and
ESP-IDF's USB host cannot translate between the two. The firmware keeps the port, and so the hub, at
full speed (`fsls_only`).

**WiFi.** The ESP32-C6 runs Espressif's ESP-Hosted firmware and is reached over SDIO. If it does not
answer, labelbee runs with Ethernet alone. One of these boards came with an old ESP-Hosted version
that stopped receiving under load, for example during an update over WiFi. If the link fails while it
is in use, labelbee restarts, which resets the C6 too. An update over WiFi
worked once the C6 had ESP-Hosted 2.13.1. With older firmware on the C6, use the cable for updates.

## Pins

| Function | GPIO |
|---|---|
| Ethernet (IP101, RMII, PHY address 1) | 28 to 31, 34, 35, 49 to 52 |
| ESP32-C6 (SDIO, reset) | 14 to 19, 54 |
| Serial console | 37, 38 |
