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
The observed direction mapping indicates that the mounted joystick's physical
left/right motion appears on the schematic's `JOY_Y` net (PA27/ADC0 channel
0), and up/down motion on `JOY_X` (PA26/ADC0 channel 1). The joycon firmware
swaps these ADC readings when assigning packet X/Y. The right joycon's
180-degree correction runs after this swap.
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
  the last decoded buttons and axes for display diagnostics after 750 ms
  without packets; game logic must check validity before acting on them.

For a display diagnostic build, add `JOYCON_TEST` to the mainboard MSPM0 CCS
compiler predefined symbols. This replaces the normal screen content with
left and right controller link state, joystick direction and raw 8-bit X/Y,
pressed buttons, joystick click, and mainboard UART byte/packet/drop counters.
The bottom `FRM`, `OVR`, `SYNC`, and `BAD` counters show UART framing errors,
hardware receive overruns, seven-byte frames starting with the sync pair, and
sync candidates rejected by packet validation. `DROPS` counts only overflow
of the MSPM0 software ring; zero drops does not imply clean UART bytes.
`POLLED` counts bytes found in UART1's hardware FIFO by the main loop; if it
accounts for most of `UART BYTES`, receive interrupts are missing arrivals.
If both remain zero while `/status` sends bytes, check the ESP GPIO1 to PA9
waveform and the two flashed firmware images.
Remove the symbol for the normal build.
The joystick direction uses a dead zone of 96 through 159; by default low X
means left and low Y means up. If the physical joystick moves the opposite
way, set `JOYCON_TEST_X_LEFT_WHEN_LOW=0` or
`JOYCON_TEST_Y_UP_WHEN_LOW=0` in that build. The raw values remain visible for
checking this on the assembled board.

The ESP8266 sketches use the ESP8266 Arduino core and the WebSockets library
used in Lab 4. Both default to SSID `UTendoSwitch` and password `utendo123`.
Change `UTENDO_AP_SSID` and `UTENDO_AP_PASSWORD` in both builds together.
The mainboard AP is `192.168.4.1`, with WebSocket port 81.
Both ESP sketches use WebSocket ping/pong heartbeats so dead connections are
released instead of occupying the server's five client slots indefinitely.
The joycon ESP sends a three-byte link status (`A5 5A C1` when Wi-Fi is
connected, `A5 5A C0` when disconnected) to the MSPM0 every 100 ms over the
ESP TX to PA9 UART line. The active-high LED on MSPM0 PA17 blinks at about
1 Hz from startup until it receives a connected status, then stays on. It
starts blinking again when it receives a disconnected status. Missing status
messages do not change the last LED state. The joycon PCB leaves ESP GPIO2
unconnected and uses MSPM0 PA22 for the Down button; the GPIO2-to-PA22 net is
on the mainboard PCB.
`WiFi.persistent(false)` only avoids saving credentials to flash; it does not
force reconnects. The joycon sketch separately enables Wi-Fi auto-reconnect.

The joycon schematic and PCB wire MSPM0 PA8 (UART1 TX) to ESP RxD and ESP TxD
to MSPM0 PA9 (UART1 RX), at 115200 baud. Its ESP reset is on PA7. The mainboard
firmware drives ESP reset high on PA25. The fabricated mainboard originally
connected PA8 to ESP TxD and PA9 to ESP RxD. With those connections corrected
by crossed wires, ESP GPIO1/UART0 TX reaches PA9/UART1 RX and PA8 reaches ESP
GPIO3/UART0 RX. The ESP sends packets with hardware `Serial` and the MSPM0
receives them with UART1 at 115200 baud. PA8 remains a high-impedance input
because the packet link only sends from ESP to MSPM0. The earlier GPIO2 to
PA22 route is unused; PA22 remains an input.
The Arduino ESP firmware handles Wi-Fi directly, so the copied MSPM0
`inc/esp8266.c` AT driver is not linked into either build.

## Debugging the link

Connect a laptop or phone to the mainboard AP, then open
`http://192.168.4.1/status`. The page shows the number of associated Wi-Fi
stations and WebSocket clients. It also shows each controller's assigned
connection, valid packet count, last packet age/sequence/buttons/axes,
rejected packet count, and bytes handed to
the mainboard hardware UART. These counters are on the ESP; `uart_bytes_sent`
does not prove the MSPM0 received the bytes. There is no text debug output on
either ESP's hardware serial pins because those pins carry controller data.
In the `JOYCON_TEST` build, compare the displayed UART packet counters with
`/status` packet counts. If `/status` increases while the displayed counters
stall, inspect the mainboard ESP GPIO1 to MSPM0 PA9 hardware UART path.
The mainboard diagnostic holds the last joystick and button values through
short packet gaps and marks them `STALE` after 750 ms without a valid packet.
The mainboard ESP no longer injects a neutral packet when a WebSocket client
disconnects; the receiver retains the last state and marks it invalid after
the timeout. Game logic must check validity before acting on held state.
The ESP/mainboard UART baud and pins must match; flash both mainboard firmware
images for this route. The joycon MSPM0 to ESP UART also uses 115200 baud.

To verify UART electrically, connect a 3.3 V logic analyzer with a common
ground. Decode joycon PA8 to ESP RxD at 115200 8N1, and mainboard ESP
GPIO1 to MSPM0 PA9 at 115200 8N1. Both carry seven-byte binary packets;
see `common/controller_packet.h`. Use a receive-only probe, not a second
transmitter on either net. The mainboard PCB's J4 debugger header has SWDIO
on pin 1, SWCLK on pin 2, GND on pin 3, and 3V3 on pin 4. An MSPM0 debugger
can watch `ControllerReceiver_BytesSeen`, `ControllerReceiver_RingDrops`, and
`ControllerReceiver_PacketsAccepted[0/1]` to confirm bytes reached the UART
and complete packets passed the decoder.

Arduino builds copy a sketch into a temporary directory, so the ESP sketch
folders carry copies of the packet headers. After editing `common/` headers,
refresh both copies before building:

```sh
cp sw/common/controller_packet.h sw/joycons/esp8266_joycon/
cp sw/common/controller_packet_stream.h sw/joycons/esp8266_joycon/
cp sw/common/controller_packet.h sw/MainboardCode/esp8266_mainboard/
```
