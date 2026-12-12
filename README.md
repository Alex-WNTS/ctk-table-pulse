# ctk-table-pulse
## Concept
A button on a restaurant table that clients can press to ask for a server and start a timer. Once the server arrives, with an RFID badge they can scan it to turn off the system. 
## tier: 2
### Tier 1 requirements
- [x] Clear creative concept: Table Pulse, a service tracker on the table for restaurant guests and floor managers
- [ ] At least 2 different sensors from the kit: HC-SR04 ultrasonic (table occupied) + LDR (room light)
- [X] At least 1 output/actuator reacting to sensor data: RGB LED, LCD1602, buzzer
- [ ] Arduino sends data over serial (`DATA` and `EVT` messages)
- [ ] Node-RED validates incoming messages with regex; malformed messages are ignored
- [ ] Dashboard shows each sensor in real time with at least one chart and one gauge
- [ ] At least 2 live statistics (min, max, average response time)
- [ ] At least 1 threshold alert on the dashboard (colour change + notification when the wait is too long)
- [ ] Raw LDR value (0–1023) shown next to the converted value (%), conversion explained below
- [ ] Clean, commented Arduino code using functions

### Tier 2 requirements
- [ ] At least 3 input components, incl. 1 not used in class: 2 push buttons, RFID reader (new), ultrasonic sensor
- [ ] Two-way communication, at least 2 dashboard controls: thresholds (`THR`), LCD message (`MSG`), reset (`RST`)
- [ ] Adjustable thresholds from the dashboard (warning and maximum wait time)
- [ ] Richer live statistics (at least 2):
  - [ ] Rolling average response time
  - [ ] Trend arrow (rising / falling / stable)
  - [ ] Number of threshold events (calls over the maximum wait)
  - [ ] Fastest / slowest response with timestamp
- [ ] Reset button for statistics
- [ ] Dashboard on at least 2 tabs: Live floor, Service stats, Settings
- [ ] Custom HTML/CSS in a template node, styled to the restaurant concept

### Deliverables
- [ ] `/arduino`: sketch (.ino) with functions and comments
- [ ] `/node-red`: exported `flows.json` + list of extra installed nodes
- [ ] `/docs`: wiring diagram + at least 2 photos of the real setup
- [ ] README: concept, tier, statistics explained, how to run, process & reflection
- [ ] At least 10 meaningful commits over at least 3 different weeks
- [ ] Demo video (2–3 min), object and dashboard visible at the same time 

## How to run it
## Process & Reflection