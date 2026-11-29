/* Mainboard ESP8266: create a Wi-Fi access point for two joycon ESP8266s.
 * Forward validated controller packets to MSPM0 UART1 at 115200 baud.
 * No Serial.print debug messages: Serial is the binary MSPM0 link.
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include "controller_packet.h"

#ifndef UTENDO_AP_SSID
#define UTENDO_AP_SSID "UTendoSwitch"
#endif
#ifndef UTENDO_AP_PASSWORD
#define UTENDO_AP_PASSWORD "utendo123"
#endif

static WebSocketsServer webSocket(81);
static uint8_t client_for_id[2] = {0xffu, 0xffu};
static uint8_t last_sequence[2] = {0, 0};

static void releaseClient(uint8_t client)
{
    for (uint8_t id = 0; id < 2; ++id) {
        if (client_for_id[id] == client) {
            uint8_t raw[CONTROLLER_PACKET_SIZE];
            ControllerPacket neutral = {id, 0, 0,
                                        (uint8_t)(last_sequence[id] + 1u),
                                        128, 128};
            client_for_id[id] = 0xffu;
            if (ctrl_pack(&neutral, raw)) {
                Serial.write(raw, CONTROLLER_PACKET_SIZE);
            }
        }
    }
}

static void webSocketEvent(uint8_t client, WStype_t type,
                           uint8_t *payload, size_t length)
{
    if (type == WStype_DISCONNECTED) {
        releaseClient(client);
        return;
    }
    if (type != WStype_BIN) return;

    ControllerPacket packet;
    if (!ctrl_unpack(payload, length, &packet)) return;

    uint8_t id = packet.controller_id;
    uint8_t other = id ^ 1u;
    if (client_for_id[other] == client) return; /* one ID per connection */
    if (client_for_id[id] != 0xffu && client_for_id[id] != client) return;

    client_for_id[id] = client;
    last_sequence[id] = packet.sequence;
    Serial.write(payload, CONTROLLER_PACKET_SIZE);
}

void setup()
{
    Serial.begin(115200);
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                      IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP(UTENDO_AP_SSID, UTENDO_AP_PASSWORD, 6, false, 4);
    webSocket.begin();
    webSocket.onEvent(webSocketEvent);
}

void loop()
{
    webSocket.loop();
}
