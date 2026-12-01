# Controller link

Each joycon MSPM0 samples its inputs at 50 Hz and sends the seven-byte packet
defined in `common/controller_packet.h` to its ESP8266 over UART1. The ESPs
send one binary WebSocket message per packet. The mainboard ESP8266 runs a Wi-Fi
access point and WebSocket server, accepts one connection for controller 0 and
one for controller 1, and forwards validated packets to the mainboard MSPM0.
All UART and WebSocket payloads are binary; do not print debug text on the
ESP8266 hardware `Serial` port.

The four direction buttons use the board's external pull-down resistors and
read high when pressed. The joystick click is wired to ground with an external
pull-up and reads low when pressed. MSPM0 internal pulls are disabled.
The right joycon is mounted 180 degrees from the left one. Its firmware swaps
up/down and left/right button meanings and reverses both joystick axes before
packing the packet. The mainboard receives the same logical orientation from
either controller; joystick click does not change under rotation.

## Firmware

- Joycon MSPM0: `joycons/main.c`. Build the left board with the default
  `CONTROLLER_ID=CONTROLLER_LEFT` (0). Set the CCS compiler predefined symbol
  `CONTROLLER_ID=CONTROLLER_RIGHT` (1) for the right board. The setting selects
  both the packet ID and the input orientation.
- Both joycon ESP8266s: `joycons/esp8266_joycon/esp8266_joycon.ino`.
- Mainboard ESP8266: `MainboardCode/esp8266_mainboard/esp8266_mainboard.ino`.
- Mainboard MSPM0: `MainboardCode/src_MSPM0/ControllerReceiver.c`, called by
  the existing main loop. Read `ControllerReceiver_State(id)` and
  `ControllerReceiver_Valid(id)` from the game logic. Invalid states have
  released buttons and centered axes after 150 ms without packets.
- Console games: `MainboardCode/src_MSPM0/ConsoleBoard.c` polls the receiver
  every millisecond and turns the two states into the console's controller
  input (controller 0 = player 1). See `Console/README.md`.

The ESP8266 sketches use the ESP8266 Arduino core and the WebSockets library
used in Lab 4. Both default to SSID `UTendoSwitch` and password `utendo123`.
Change `UTENDO_AP_SSID` and `UTENDO_AP_PASSWORD` in both builds together.
The mainboard AP is `192.168.4.1`, with WebSocket port 81.

The custom boards wire MSPM0 PA8 (UART1 TX) to ESP RxD and ESP TxD to MSPM0
PA9 (UART1 RX), at 115200 baud. The joycon ESP reset is on PA7; the mainboard
ESP reset is on PA25. The Arduino ESP firmware handles Wi-Fi directly, so the
copied MSPM0 `inc/esp8266.c` AT driver is not linked into either build.

Arduino builds copy a sketch into a temporary directory, so the ESP sketch
folders carry copies of the packet headers. After editing `common/` headers,
refresh both copies before building:

```sh
cp sw/common/controller_packet.h sw/joycons/esp8266_joycon/
cp sw/common/controller_packet_stream.h sw/joycons/esp8266_joycon/
cp sw/common/controller_packet.h sw/MainboardCode/esp8266_mainboard/
```
