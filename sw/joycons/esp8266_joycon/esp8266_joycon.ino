/* Flash this sketch to each joycon ESP8266. The attached MSPM0 chooses
 * controller ID 0 or 1 and sends seven-byte packets on UART at 115200 baud.
 * ESP GPIO1 (TX) -> MSPM0 PA9, ESP GPIO3 (RX) <- MSPM0 PA8.
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WebSocketsClient.h>
#include "controller_packet_stream.h"

#ifndef UTENDO_AP_SSID
#define UTENDO_AP_SSID "UTendoSwitch"
#endif
#ifndef UTENDO_AP_PASSWORD
#define UTENDO_AP_PASSWORD "utendo123"
#endif

static WebSocketsClient webSocket;
static ControllerPacketStream incoming;
static bool connected = false;
static unsigned long lastStatusMs = 0;

static void webSocketEvent(WStype_t type, uint8_t *payload, size_t length)
{
    (void)payload;
    (void)length;
    if (type == WStype_CONNECTED) connected = true;
    if (type == WStype_DISCONNECTED) connected = false;
}

void setup()
{
    Serial.begin(115200);
    controller_packet_stream_init(&incoming);
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(UTENDO_AP_SSID, UTENDO_AP_PASSWORD);
    webSocket.begin("192.168.4.1", 81, "/");
    webSocket.onEvent(webSocketEvent);
    webSocket.setReconnectInterval(1000);
    webSocket.enableHeartbeat(5000, 2000, 2);
}

void loop()
{
    ControllerPacket packet;
    uint8_t raw[CONTROLLER_PACKET_SIZE];

    /* Drain UART even while Wi-Fi is disconnected. Fresh state follows at
     * the next sample; old samples are never queued for later playback. */
    while (Serial.available() > 0) {
        uint8_t byte = (uint8_t)Serial.read();
        if (controller_packet_stream_push(&incoming, byte, &packet, raw) &&
            connected) {
            webSocket.sendBIN(raw, CONTROLLER_PACKET_SIZE);
        }
    }
    webSocket.loop();

    /* PA17 is on the MSPM0, so report the link state over ESP TX -> PA9.
     * Repeat it so the MSPM0 can detect an ESP reset or a stalled link. */
    unsigned long now = millis();
    if (now - lastStatusMs >= 100) {
        const uint8_t status[] = {
            0xa5, 0x5a,
            (uint8_t)((connected && WiFi.status() == WL_CONNECTED) ? 0xc1 : 0xc0)
        };
        Serial.write(status, sizeof(status));
        lastStatusMs = now;
    }
}
