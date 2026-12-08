# BLE Mesh Node

An ESP32 firmware that turns the board into a node of a small Bluetooth LE broadcast mesh, with a built-in Wi-Fi dashboard, admin panel and JSON API.

Nodes talk to each other using BLE advertisements (no pairing, no connections). Every node relays messages it hears, so text can hop across several nodes. Each node also runs its own Wi-Fi access point that serves a live dashboard, so you can watch the mesh from a phone or laptop with no internet.

## Features

- Chat over BLE advertisements, relayed hop by hop (start TTL 8)
- Long messages split into up to 4 fragments and reassembled on receipt
- Duplicate suppression so messages are never relayed in loops
- Periodic beacons so nodes discover each other, with RSSI, packet loss and distance estimates
- Scans and lists every nearby BLE device, not just mesh nodes
- Serial Monitor chat and a `/stats` command
- OLED display: animated boot screen, ready screen and the latest message with hops, signal and age
- Onboard LED (GPIO 2): boot blink, heartbeat, and blink patterns for messages
- Wi-Fi access point with a live dashboard (charts, tables, system and sensor info)
- Admin panel: API keys, Wi-Fi name and password, admin password, reboot
- Read-only JSON API protected by API keys
- Settings and keys stored in flash (survive reboots)

## Requirements

- An ESP32 board with BLE and Wi-Fi (classic ESP32 is the default target; S2 is not suitable, it has no BLE)
- Arduino IDE 2.x (or arduino-cli)
- ESP32 Arduino core (Espressif)
- Library: **NimBLE-Arduino 2.x** (by h2zero)
- Library: **U8g2** (by olikraus), only needed when the OLED is enabled
- Optional: 0.96" 128x64 I2C OLED (SSD1306, address 0x3C)

Bundled libraries (`WiFi`, `WebServer`, `Preferences`) come with the ESP32 core.

## Hardware

### OLED wiring (I2C)

| OLED | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Default address is `0x3C`. If your display is a 1.3" SH1106 model, set `OLED_SH1106` to `1` in `config.h`. If it is upside down, set `OLED_FLIP` to `1`. If the display is not found at boot, the firmware prints a message and carries on without it.

### What the OLED shows

- **Boot:** a radio-wave animation with a progress bar and the current step (Booting, Starting Wi-Fi, Starting BLE, Mesh ready)
- **Ready screen (2.5 s):** node ID, Wi-Fi name and IP address
- **Normal screen:** nodes online and message count at the top, the newest message (own or received) wrapped over 4 lines, and at the bottom hops, signal strength and age. Long messages switch pages automatically.
- **No messages yet:** a waiting screen with the Wi-Fi name and IP

### Onboard LED (GPIO 2)

| State | LED |
|---|---|
| Booting | blinks with the animation |
| Idle | short heartbeat blink every 2 s |
| Message received | 3 quick blinks |
| Message sent | 1 longer blink |

GPIO 2 is the blue LED on most ESP32 dev boards. If your LED is on another pin or is active-low, change `LED_PIN` and `LED_ACTIVE_HIGH` in `config.h`.

## Install and flash

1. Install the ESP32 board package and the NimBLE-Arduino library.
2. Open the `ble_mesh_node` folder and open `ble_mesh_node.ino`. The folder name must stay `ble_mesh_node`.
3. Select your board (for example **ESP32 Dev Module**) and port.
4. Upload.
5. Open the Serial Monitor at **115200 baud**.

### Prebuilt single firmware file

Use **Sketch > Export Compiled Binary** to produce a `.merged.bin`, then flash it at address `0x0`:

```
esptool.py --chip esp32 write_flash 0x0 ble_mesh_node.ino.merged.bin
```

Or use a browser flasher such as https://espressif.github.io/esp-launchpad/ with the same file at `0x0`.

A binary only works on the chip type it was built for.

## Using it

### Serial Monitor

- Type a line and press Enter to broadcast it to the mesh.
- Type `/stats` to print the network statistics table.
- Stats also print automatically every 30 seconds.
- Received messages look like: `[ESP32] hello   (2 hops, -71 dBm)`
- Maximum text length is 82 bytes with the default node name.

### Wi-Fi dashboard

| Item | Default |
|---|---|
| SSID | `MeshNode-XXXX` (last two bytes of the AP MAC) |
| Wi-Fi password | `p@ssw0rd` |
| Dashboard | http://192.168.4.1 |
| Admin panel | http://192.168.4.1/admin |
| Admin user | `admin` |
| Admin password | `admin@123` |
| Wi-Fi channel | 11 |
| Max clients | 4 |

The dashboard shows temperature, heap, BLE advert rate, best neighbour RSSI, mesh nodes, nearby BLE devices, live messages, Wi-Fi clients, memory and flash use, sensors and system details.

The dashboard is public by default. Set `DASHBOARD_PUBLIC` to `0` in `config.h` to require the admin login.

### Admin panel

- Create and delete API keys (up to 8)
- Change the Wi-Fi SSID and password (applies after reboot)
- Change the admin password
- Reboot the board

**Change both default passwords after the first login.**

### JSON API

All endpoints are `GET` and return JSON. Send the key in a header or in the query string:

```
curl -H "X-API-Key: YOUR_KEY" http://192.168.4.1/api/v1/all
curl "http://192.168.4.1/api/v1/mesh?key=YOUR_KEY"
```

| Endpoint | Content |
|---|---|
| `/api/v1/all` | everything below in one response |
| `/api/v1/system` | chip, memory, flash, MACs, reset reason, uptime |
| `/api/v1/sensors` | chip temperature, hall sensor, touch pins, ADC |
| `/api/v1/wifi` | access point info and connected clients |
| `/api/v1/ble` | radio state and nearby BLE devices |
| `/api/v1/mesh` | mesh counters and known nodes |
| `/api/v1/messages` | the last 10 messages |

Python example:

```python
import requests
r = requests.get("http://192.168.4.1/api/v1/ble", headers={"X-API-Key": "YOUR_KEY"})
print(r.json())
```

## How the mesh works

- Packets are sent as BLE non-connectable advertisements using manufacturer data with company ID `0xFFFF`.
- Two packet types: chat (`VER_CHAT`) and beacon (`VER_BEACON`).
- A chat message is built as `[name length][name][text]`, split into chunks of 22 bytes (max 4 fragments).
- Each fragment carries a 24-bit message ID, fragment index, fragment count and a 4-bit TTL.
- A node that receives a new fragment relays it with TTL minus 1. Already seen fragments are dropped.
- Beacons go out every 5 seconds and carry node ID, name, sequence number, how many nodes the sender hears and its queue length. Missing sequence numbers are counted as packet loss.
- A node counts as online if heard in the last 30 seconds.
- The radio scans continuously and advertises one queued packet at a time.

## Project layout

| File | Purpose |
|---|---|
| `ble_mesh_node.ino` | `setup()` and `loop()` |
| `config.h` | all settings and platform includes |
| `types.h` | shared data structures |
| `state.h/.cpp` | shared counters and globals |
| `tx_queue`, `seen_cache` | transmit queue, duplicate filter |
| `mesh_nodes`, `mesh_protocol`, `messages` | neighbour table, packet handling, messages and reassembly |
| `ble_devices`, `ble_radio` | nearby device tracking, scanning, advertising, beacons |
| `stats` | serial stats table |
| `display` | OLED boot animation, ready screen and message screen |
| `led` | onboard LED heartbeat and blink patterns |
| `json_writer`, `json_sections` | JSON output |
| `web_server`, `web_http`, `web_auth`, `web_handlers` | access point, responses, authentication, routes |
| `web_css.h`, `web_dash.h`, `web_admin.h`, `web_pages.h` | embedded web pages |

## Configuration

Edit `config.h` before building:

| Setting | Meaning |
|---|---|
| `NODE_NAME` | name shown to other nodes (max 12 chars) |
| `START_TTL` | maximum hops for a message |
| `BEACON_MS` | beacon interval |
| `NODE_TIMEOUT_MS` | time before a node is shown offline |
| `WIFI_CHANNEL`, `WIFI_MAX_CLIENTS` | access point settings |
| `DEFAULT_WIFI_PASS`, `DEFAULT_ADMIN_PASS` | first-boot passwords |
| `DASHBOARD_PUBLIC` | `1` public dashboard, `0` require login |
| `ADC_PIN`, `ADC_RATIO` | ADC input pin and voltage divider ratio |
| `OLED_ENABLED` | `0` removes the OLED code and the U8g2 dependency |
| `OLED_SDA`, `OLED_SCL`, `OLED_ADDR` | OLED pins and I2C address |
| `OLED_SH1106`, `OLED_FLIP` | controller type and screen rotation |
| `OLED_PAGE_MS`, `OLED_SPLASH_MS` | page switch time and ready-screen time |
| `LED_PIN`, `LED_ACTIVE_HIGH` | status LED pin and polarity |
| `LED_HEARTBEAT_MS` | heartbeat blink interval |

Give each board a different `NODE_NAME` if you want to tell them apart.

## Troubleshooting

- **Compile error about `NimBLEScanCallbacks`:** you have NimBLE-Arduino 1.x. Install 2.x.
- **Nodes do not see each other:** check distance, antennas and that all boards run this firmware.
- **Cannot connect to the Wi-Fi:** use the SSID and password printed on the Serial Monitor at boot. A forgotten changed password needs a flash erase (`esptool.py erase_flash`) and reflash.
- **OLED stays blank:** check wiring (SDA 21, SCL 22), power, and the address in `config.h`. Common addresses are `0x3C` and `0x3D`. Try `OLED_SH1106 1` for 1.3" screens.
- **Compile error about `U8g2lib.h`:** install the U8g2 library, or set `OLED_ENABLED` to `0`.
- **Sketch too large:** choose a larger partition scheme such as **Huge APP** in the Tools menu.
- **Brownout resets:** use a better USB cable or power supply.
- **Dashboard shows offline:** reconnect to the board's Wi-Fi.

## Security notes

- Default passwords are public. Change them.
- The Wi-Fi and admin passwords are printed on the Serial Monitor at boot.
- Mesh messages are not encrypted or authenticated. Anyone nearby can read and send them.
- The Wi-Fi AP uses WPA2 with the password you set, but the web pages use plain HTTP.
