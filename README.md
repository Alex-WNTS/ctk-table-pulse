# ctk-table-pulse

**Table Pulse**: a service tracker that sits on a restaurant table.
## Photos
![Setup](docs/1797185888.515634.jpg)
![Close-up](docs/1797185897.23595.jpg)
![SolderJob](docs/1797185879.155092.jpg)
![NanoConnections](docs/1797185903.3346992.jpg)

## Demo video
[Watch the demo](docs/1797185862.933941.MOV)

![Wiring diagram](docs/wiring_diagram.png)

## Concept
I work as a server in a restaurant, and on busy nights it's hard to know which table has been waiting the longest. Table Pulse is a small box on the table:

1. A guest presses **Call server** or **Bill please**.
2. A wait timer starts. The RGB LED shows how long the guest has been waiting: **green**, then **orange** (warning), then **red with a beeping buzzer** (too long). The LCD shows the wait in seconds.
3. The server taps their **RFID badge** on the box. The timer stops, the LED turns blue, the LCD says "Thank you!" and the wait time is sent to Node-RED.
4. An **ultrasonic sensor** detects whether someone is sitting at the table, and an **LDR** dims the LED in a dark dining room so it doesn't blind the guests.

Node-RED turns this into a dashboard for the floor manager: live table status, response-time statistics, and settings that are sent back to the table.

## Tier: 2

### Tier 1 requirements
- [x] Clear creative concept: Table Pulse, a service tracker on the table for restaurant guests and floor managers
- [x] At least 2 different sensors from the kit: HC-SR04 ultrasonic (table occupied) + LDR (room light)
- [x] At least 1 output/actuator reacting to sensor data: RGB LED (brightness follows the LDR), LCD1602, buzzer
- [x] Arduino sends data over serial (`DATA` and `EVT` messages)
- [x] Node-RED validates incoming messages with regex; malformed messages go to a debug output and are ignored
- [x] Dashboard shows each sensor in real time: distance gauge, LDR raw + % gauges, response-time chart
- [x] At least 2 live statistics: average, fastest and slowest response time
- [x] Threshold alert on the dashboard: table card turns orange/red, plus a pop-up notification when the wait goes over the max
- [x] Raw LDR value (0–1023) shown next to the converted value (%), see [LDR conversion](#ldr-conversion)
- [x] Clean, commented Arduino code using functions

### Tier 2 requirements
- [x] At least 3 input components, incl. 1 not used in class: 2 push buttons, **RC522 RFID reader (new)**, ultrasonic sensor
- [x] Two-way communication, 3 dashboard controls: thresholds (`THR`), LCD message (`MSG`), reset table (`RST`)
- [x] Adjustable thresholds from the dashboard (warning and maximum wait time, two sliders)
- [x] Richer live statistics:
  - [x] Rolling average response time (last 10 calls)
  - [x] Trend arrow (rising / falling / stable)
  - [x] Number of threshold events (calls over the maximum wait)
  - [x] Fastest / slowest response with timestamp
  - [x] Calls per type (service vs. bill), occupancy time, time since last server visit
- [x] Reset button for statistics
- [x] Dashboard on 3 tabs: Live floor, Service stats, Settings
- [x] Custom HTML/CSS in template nodes, styled like a restaurant (dark wood, cream text, gold accents)

### Deliverables
- [x] `/arduino`: main sketch `table_pulse_final` + a separate test sketch for every component
- [x] `/Node-RED`: exported `table_pulse_flow.json` + list of extra nodes (see below)
- [X] `/docs`: wiring diagram + at least 2 photos of the real setup
- [x] README: concept, tier, statistics explained, how to run, process & reflection
- [x] At least 10 meaningful commits over at least 3 different weeks
- [X] Demo video (2–3 min), object and dashboard visible at the same time

## Hardware

| Part | Role | Pins |
|---|---|---|
| Arduino Nano (ATmega328P, CH340 USB) | microcontroller | — |
| Push button 1 "Call server" | input | D2 (INPUT_PULLUP) |
| Push button 2 "Bill please" | input | A2 used as digital (INPUT_PULLUP) |
| RC522 RFID reader + badges | input (new, not in class) | RST D9, SDA D10, MOSI D11, MISO D12, SCK D13, **3.3 V** |
| HC-SR04 ultrasonic | sensor | TRIG D7, ECHO D8 |
| LDR + 10 kΩ resistor | sensor (analog) | A6 |
| RGB LED (common cathode) + 3× 220 Ω | output | R D3, G D5, B D6 (PWM) |
| LCD1602 with I2C backpack (0x27) | output | SDA A4, SCL A5 |
| Active buzzer | output | D4 |

The full wiring is in [`docs/wiring_diagram.png`](docs/wiring_diagram.png). Important: the RC522 runs on **3.3 V**, not 5 V.

## How it works

### Arduino: state machine
The sketch never uses `delay()`. Everything runs on `millis()`, so the buttons, RFID reader and sensors keep working while the timer is running.

```
IDLE ──(button)──▶ CALLED ──(RFID badge)──▶ ARRIVED ──(after 3 s)──▶ IDLE
                    green → orange → red + buzzer
```

- **IDLE**: LED off, LCD shows "Table Pulse" + the message from the dashboard.
- **CALLED**: the timer runs. LED colour depends on the wait: green below `warn`, orange below `max`, red + buzzer above `max`.
- **ARRIVED**: LED blue, LCD "Thank you! Wait was Xs", then back to IDLE.

### Serial protocol (9600 baud, one line per message)
**Arduino → Node-RED**

| Message | Meaning |
|---|---|
| `DATA,<distance_cm>,<ldr_raw>,<occupied 0/1>` | sensor values, every 500 ms |
| `EVT,CALL,SERVICE` / `EVT,CALL,BILL` | guest pressed a button |
| `EVT,ARRIVE,<uid_hex>,<wait_s>` | server tapped badge, with the wait in seconds |

**Node-RED → Arduino**

| Command | Effect |
|---|---|
| `THR,<warn_s>,<max_s>` | new thresholds (only accepted if `max > warn > 0`) |
| `MSG,<text>` | idle message on the LCD (max 16 characters) |
| `RST` | reset the table to IDLE |

### Validation (regex)
Every line from the Arduino goes through the **Parse & validate** function node. Only lines that match one of these patterns are used; everything else goes to a debug node and is ignored:

```
^DATA,(\d{1,3}),(\d{1,4}),([01])$
^EVT,CALL,(SERVICE|BILL)$
^EVT,ARRIVE,([0-9A-F]{2,20}),(\d{1,5})$
```

### LDR conversion
The Nano's analog input gives a raw value from **0 to 1023** (10-bit ADC, 0–5 V). Node-RED converts it to a percentage:

```
percent = round(raw / 1023 × 100)
```

Both values are shown next to each other on the Live floor tab. On the Arduino the same raw value sets the LED brightness: `map(ldrRaw, 0, 1023, 10, 255)`, so the LED is dimmer in a dark room.

### Statistics explained
All statistics are calculated in the **Statistics (server arrived)** function node each time a server taps their badge.

| Statistic | How it's calculated |
|---|---|
| Rolling average | average of the last 10 wait times (older ones are dropped) |
| Fastest / slowest | lowest and highest wait so far, with the time it happened |
| Calls over max | +1 each time the wait was ≥ the max threshold |
| Trend | new average compared to the previous one: more than 1 s higher = ↑ rising (slower service), more than 1 s lower = ↓ falling, otherwise → stable |
| Calls per type | count of `SERVICE` vs `BILL` calls (bar chart) |
| Occupied for | time since the ultrasonic sensor first saw someone closer than 60 cm |
| Last server visit | time since the last badge tap |

RFID badge UIDs are linked to a server name with a lookup table in the same node, so the event log shows e.g. "Alex arrived after 12s".

### Dashboard
1. **Live floor**: table card (status, live wait timer in green/orange/red, occupied, last visit), distance gauge, LDR raw and % gauges, pop-up alert when the wait is too long.
2. **Service stats**: average, fastest, slowest, calls over max, trend, response-time chart, calls-per-type chart, event log, reset button.
3. **Settings**: sliders for the orange and red thresholds, LCD message, reset table button.

## How to run

### Arduino
1. Install the Arduino IDE and the **CH340 driver** (needed for clone Nanos if no COM port shows up).
2. Library Manager: install **LiquidCrystal I2C** (Frank de Brabander) and **MFRC522** (GithubCommunity).
3. Wire everything as in the wiring diagram.
4. Open `arduino/table_pulse_final/table_pulse_final.ino`.
5. Tools → Board: **Arduino Nano**, Processor: **ATmega328P** (try **ATmega328P (Old Bootloader)** if upload fails), select the COM port, upload.
6. Optional check: Serial Monitor at 9600 baud should print a `DATA,...` line every 500 ms. **Close the Serial Monitor before starting Node-RED**, because only one program can use the COM port.

### Node-RED
1. Install Node.js, then `npm install -g --unsafe-perm node-red`, and start with `node-red`.
2. Menu → Manage palette → Install these extra nodes:
   - `node-red-dashboard` (classic dashboard: gauges, charts, sliders, templates, notifications)
   - `node-red-node-serialport` (serial in / serial out)
3. Menu → Import → select `Node-RED/table_pulse_flow.json` → Deploy.
4. Open the **Arduino Nano** serial-port config node and set the right COM port (mine is `COM4`), 9600 baud.
5. Open the dashboard at <http://localhost:1880/ui>.

**Testing without the Arduino:** the flow has inject nodes ("Test without Arduino") that send fake `DATA` / `EVT` lines, including an invalid one to show the regex filter.

**Quick demo:** on the Settings tab set orange to 10 s and red to 20 s, so you can see the full green → orange → red → buzzer → alert cycle in 20 seconds.

## Process & reflection

### How it went
- **Week 1 (15–17 Nov):** brainstormed three concepts and chose Table Pulse because it comes from my own job as a server. Set up Git and GitHub with VS Code for the first time, and built the first sketch: the call button and RGB LED with `millis()`.
- **Week 2 (29 Nov):** tested each new component on its own with a separate sketch (I2C scanner + LCD, buzzer, RFID). Testing one part at a time made it much easier to find problems.
- **Week 3–4 (12 Dec):** second button, ultrasonic sensor and LDR, then combined everything into one state machine sketch. Built the Node-RED flow and dashboard, then polished the CSS and the LED brightness.

### Problems and how I solved them
- **LCD without I2C:** the LCD in my kit had no I2C backpack, so it would need 6+ data pins. I bought an LCD with I2C built in, which only needs A4 and A5. The I2C scanner sketch showed me its address (0x27).
- **Arduino Nano instead of UNO:** smaller, so it fits better in a table box (teacher approved). Because it's a clone it needed the CH340 driver and I need to change to the "Old Bootloader" setting. A6 and A7 on the Nano are analog-only, so I used A6 for the LDR and A2 as a digital pin for the second button.
- **RFID on 3.3 V:** the RC522 isn't 5 V tolerant, so it's powered from the 3V3 pin. I also had to solder its header pins.
- **RFID needed the pins soldered:** The RFID module came without the pins soldered, I had to find time to go home to my dad's and solder the pins myself. That greatly impacted my timing on the assignment. It was also my first time soldering so I almost burnt the pcb of the RFID reader.
- **LED brightness barely changed:** the LDR was right next to the LED, so it was measuring the LED's own light. Moving the LDR away and lowering the minimum brightness fixed it.
- **Node-RED:** I missed the Node-RED class, so I had to learn it on my own: installing it, the serial nodes, function nodes with `flow` context, and the dashboard nodes. The side menu text was unreadable at first with my custom CSS; switching to the dark theme and adding CSS for the menu fixed it.
- **Serial port busy:** Node-RED couldn't open the COM port while the Arduino IDE Serial Monitor was open.

### What I learned
- Why `millis()` is better than `delay()`: with `delay()` the RFID reader and buttons would freeze while the timer runs.
- How a state machine keeps the code organised: each state has its own clear behaviour.
- How to design a simple text protocol and validate it with regex so bad data can't break the statistics.
- How to send commands both ways between a dashboard and a microcontroller.
- Working with Git: 1. Setting up a repo and connecting VS Code to it.
                    2. Small commits after every working step made it easy to go back.

### What I would improve
- Support several tables, each with its own ID in the protocol (`DATA,<table>,...`), and show a floor plan on the dashboard.
- Save the statistics to a file or database so they survive a Node-RED restart.
- Put everything in a 3D-printed or wooden box and make it run on a battery with Wi-Fi (e.g. an ESP32) instead of a USB cable.
