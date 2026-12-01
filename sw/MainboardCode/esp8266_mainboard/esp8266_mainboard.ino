/* Mainboard ESP8266: create a Wi-Fi access point for two joycon ESP8266s.
 * The fabricated PCB connects ESP RxD/GPIO3 to MSPM0 PA9/UART1_RX, so
 * software UART transmits controller packets from GPIO3 at 115200 baud.
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>
#include <WebSocketsServer.h>
#include "controller_packet.h"

#ifndef UTENDO_AP_SSID
#define UTENDO_AP_SSID "UTendoSwitch"
#endif
#ifndef UTENDO_AP_PASSWORD
#define UTENDO_AP_PASSWORD "utendo123"
#endif

static WebSocketsServer webSocket(81);
static ESP8266WebServer debugServer(80);
static EspSoftwareSerial::UART mspUart;
static uint8_t client_for_id[2] = {0xffu, 0xffu};
static uint8_t last_sequence[2] = {0, 0};
static ControllerPacket last_packet[2];
static uint32_t packet_count[2] = {0, 0};
static uint32_t last_packet_ms[2] = {0, 0};
static uint32_t rejected_count = 0;
static uint32_t uart_byte_count = 0;

static void sendStatus()
{
    char body[512];
    unsigned long now = millis();
    snprintf(body, sizeof(body),
             "{\"wifi_stations\":%u,\"websocket_clients\":%u,"
             "\"rejected_packets\":%lu,"
             "\"uart_bytes_sent\":%lu,\"controllers\":["
             "{\"id\":0,\"connected\":%s,\"packets\":%lu,\"age_ms\":%lu,"
             "\"sequence\":%u,\"buttons\":%u,\"click\":%u,\"x\":%u,\"y\":%u},"
             "{\"id\":1,\"connected\":%s,\"packets\":%lu,\"age_ms\":%lu,"
             "\"sequence\":%u,\"buttons\":%u,\"click\":%u,\"x\":%u,\"y\":%u}]}",
             (unsigned)WiFi.softAPgetStationNum(),
             (unsigned)webSocket.connectedClients(),
             (unsigned long)rejected_count, (unsigned long)uart_byte_count,
             client_for_id[0] != 0xffu ? "true" : "false",
             (unsigned long)packet_count[0],
             (unsigned long)(packet_count[0] ? now - last_packet_ms[0] : 0),
             last_packet[0].sequence, last_packet[0].buttons,
             last_packet[0].joystick_click, last_packet[0].x, last_packet[0].y,
             client_for_id[1] != 0xffu ? "true" : "false",
             (unsigned long)packet_count[1],
             (unsigned long)(packet_count[1] ? now - last_packet_ms[1] : 0),
             last_packet[1].sequence, last_packet[1].buttons,
             last_packet[1].joystick_click, last_packet[1].x, last_packet[1].y);
    debugServer.send(200, "application/json", body);
}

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
                uart_byte_count += mspUart.write(raw, CONTROLLER_PACKET_SIZE);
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
    if (!ctrl_unpack(payload, length, &packet)) {
        ++rejected_count;
        return;
    }

    uint8_t id = packet.controller_id;
    uint8_t other = id ^ 1u;
    if (client_for_id[other] == client ||
        (client_for_id[id] != 0xffu && client_for_id[id] != client)) {
        ++rejected_count;
        return;
    }

    client_for_id[id] = client;
    last_sequence[id] = packet.sequence;
    last_packet[id] = packet;
    last_packet_ms[id] = millis();
    ++packet_count[id];
    uart_byte_count += mspUart.write(payload, CONTROLLER_PACKET_SIZE);
}

void setup()
{
    /* RX is unused; GPIO3 is the ESP's normal UART RX pad, used as GPIO TX. */
    mspUart.begin(115200, SWSERIAL_8N1, -1, 3, false);
    mspUart.enableIntTx(false); /* Keep bit timing stable during each byte. */
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                      IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP(UTENDO_AP_SSID, UTENDO_AP_PASSWORD, 6, false, 4);
    webSocket.begin();
    webSocket.onEvent(webSocketEvent);
    debugServer.on("/status", HTTP_GET, sendStatus);
    debugServer.begin();
}

void loop()
{
    webSocket.loop();
    debugServer.handleClient();
}
