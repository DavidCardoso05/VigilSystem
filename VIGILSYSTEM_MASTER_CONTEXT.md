# VigilSystem — Master Context

| Field | Value |
|---|---|
| Document | `VIGILSYSTEM_MASTER_CONTEXT.md` — single source of truth (SSOT) for VigilSystem |
| Version | **1.14** — 2026-12-21. v1.0 approved by David and distributed to the repository and the Claude Project; v1.1 adds DEC-013 (Phase 4 presentation decisions); v1.2 adds DEC-014 (intrusion `ALARM_SILENCED` event removed); v1.3 adds DEC-015 (Pi and broker ready for several homes, app for one home); v1.4 adds DEC-016 (app MQTT session handling); v1.5 adds DEC-017 (`CLAUDE.md` local only) and the work split by slice (§M.4); v1.6 adds DEC-018 (`BlockingQueue` contract and implementation) and the implementation status of 28 Nov; v1.7 adds DEC-019 (`AlarmLogic` contract, slice 1) and the `OutputPolicy` fix; v1.8 adds DEC-020 (thread base classes `WorkerThread`, `PeriodicThread`, `QueueThread<T>`, slice 2) and the implementation status of 2 Dec; v1.9 adds DEC-021 (`AlarmControllerThread`, slice 2; amends DEC-018 (7)) and the implementation status of 8 Dec; v1.10 adds DEC-022 (`FireFsm`, slice 3; MQ-2 start-up baseline; N-15 closed); v1.11 adds DEC-023 (PIN checking, slice 4); v1.12 adds DEC-024 (storage, slice 5) and records the status, divergences and problems of Ana's commits of 11–21 Dec (§J, §J.1 DR-12…DR-19); v1.13 adds DEC-025 (MQTT on the Pi, slice 6; amends DEC-012 12.1), approved by David; v1.14 adds DEC-026 (retry of refused sensor and power events) and DEC-027 (`main`, slice 7; amends DEC-021 (6) and the stop order of §E.7) |
| Last consolidation | 2026-11-09 |
| Maintained by | Claude, only with explicit approval from David Cardoso (see §O and `VIGILSYSTEM_GUIDELINES.md`) |
| Team | Group 8 — David Cardoso (PG63873), Ana Sofia Cunha (A107017) |
| Language | Technical English (conversations with David are in European Portuguese) |

> **Tags.** Every statement below is tagged when it is not an approved, verified fact:
> **[APPROVED]** decided by David · **[VERIFIED]** checked against a file or a test result ·
> **[UNVERIFIED]** stated in a document but not checked · **[ASSUMPTION]** reasonable belief, not confirmed ·
> **[OPEN]** waiting for a decision or a measurement · **[PROPOSAL]** suggested, not approved.
> Untagged statements in §C–§F and §I describe the current approved design.

---

## 0. How to use this document

### 0.1 Authority and precedence (DEC-011)

1. **This document** describes the current approved state and the full decision history.
2. **`VIGILSYSTEM_GUIDELINES.md`** says how to work on the project (rules, SOLID, diagrams, maintenance).
3. **Specialised documents in `docs/`** (Implementation Guide, hardware specification, design-deck change list) hold detail. They derive from this document; if they disagree with it, this document wins and the disagreement is recorded in §N.
4. **`docs/archive/`** holds superseded documents, kept only as history. Never implement from them.

Mandatory course requirements (§B.1) rank above every design decision. A conflict between them is reported to David, never resolved silently.

**Never** treat a document as current because of its date or its name. Several documents dated 2–5 Nov 2026 describe a superseded design (§N.3).

### 0.2 Which section answers which question

| Question | Section |
|---|---|
| What is VigilSystem and what must it do? | §A, §B |
| What is the approved design? | §C (overview), §D (hardware), §E (software), §I (communication) |
| Why is it like that? What else was considered? | §G (decision records), §H (simplification history) |
| How is SOLID applied? | §F |
| What exists, what works, what has been tested? | §J, §K |
| What must the presentation show? | §L |
| What is left to do? What is still undecided? | §M, §N |
| How must Claude work with the team? | §O and `VIGILSYSTEM_GUIDELINES.md` |

### 0.3 Rules for future conversations

- Before proposing any architectural change, read §C, §E, §G and §N. Settled decisions are reopened only for a **new** problem, and only with David's authorization.
- Decision identifiers: `DEC-001…DEC-012` (simplification review and consolidation, 8–9 Nov 2026); `D-01…D-51` (earlier design decisions, status in §G.3). DEC-013 (presentation, 9 Nov), DEC-014, DEC-015 and DEC-016 (14 Nov), DEC-017 (18 Nov), DEC-018 and DEC-019 (28 Nov), DEC-020 (2 Dec), DEC-021 (8 Dec), DEC-022 (9 Dec), DEC-023 (10 Dec), DEC-024 (15 Dec), DEC-025, DEC-026 and DEC-027 (21 Dec) followed. New decisions continue at `DEC-028`.
- Slide numbers refer to the **88-slide Design deck of 8 Nov 2026** unless stated otherwise (see §L.4: the deck stored in the Claude Project is an older 61-slide version).

### 0.4 Sources reviewed for this consolidation

| Source | Date | How it was used |
|---|---|---|
| This conversation (simplification review) | 8–9 Nov 2026 | Primary source for DEC-001…DEC-011. The part before the context summary is known only through that summary and the decision log written at the time |
| `claude/VigilSystem – Simplification Decision Log.md` (Portuguese) | 8–9 Nov | Full record of DEC-001…DEC-010 |
| `claude/VigilSystem – Presentation Changes (DEC-001 to DEC-006).md` (Portuguese; covers DEC-001…DEC-010) | 9 Nov | Slide-by-slide change list for the 88-slide deck |
| Implementation Guide (Project copy and repo copy `docs/IMPLEMENTATION_GUIDE.md`) | 4 Nov | Detailed rules still valid where not superseded (§G.3) |
| Design Decisions Record, Revision Plan (+ pointer), Class Diagram, Package Diagram, Class Diagrams for Slides, Diagrams Work Log, Data Storage/ERD/Cloud updates, MQTT Broker Selection, Mobile App GUI Design, Hardware Context | 27 Oct – 4 Nov | Historical design states; valid facts carried over with their status |
| Analysis deck `G8_VigilSystem_A_Presentation.pptx` | 25 Oct | Requirements and constraints (§B) |
| Design deck, 88-slide version (uploaded to the conversation) | 8 Nov | Current presentation baseline |
| Design deck, 61-slide version (in the Claude Project) and repo PDF (61 slides, 3 Nov) | 2–3 Nov | Older versions |
| Repository `~/VigilSystem` (read-only; `secrets/` not opened) | 3–5 Nov | Implementation status (§J) |

All Claude Project documents listed above were archived in `docs/archive/` on 9 Nov 2026 and then removed from the Project (confirmed by David); the index is `docs/archive/README.md`.

**Not available:** earlier conversations (2–5 Nov); the Claude Project memory; the full text of the contradiction list CON-01…CON-19 (only CON-01, 02, 03, 06, 08, 12 and 19 are recoverable); the original list of ten global working rules; `NEXT_3_HOURS.md`; "Threads Implementation Class Plan (3h)"; "Design Deck: Changes To Make (31 Oct)"; the Figma prototype; the official course syllabus.

---

## A. Project identity and overview

| Item | Value |
|---|---|
| Name | **VigilSystem** — smart home security and environmental hazard monitoring system |
| Group | Group 8: David Cardoso (PG63873) and Ana Sofia Cunha (A107017) |
| Programme | MEEIC (Master in Industrial Electronics and Computers Engineering), Universidade do Minho, ESRG — Embedded Systems Research Group |
| Courses | SEA (Sistemas Embebidos Avançados) and STR (Sistemas de Tempo Real) |
| Ownership | David: cloud, MQTT contract, communication thread and classes, Flutter app. Ana: hardware, the `vigil_pwm` driver, the hardware-facing threads |
| Phase (9 Nov 2026) | Design phase closing (simplification review done; presentation not yet updated). Implementation started only as a laptop prototype of the superseded architecture (§J) |
| Deliverable language | English (slides and report) |

### A.1 Problem

Commercial home alarms are expensive, rely on proprietary hardware and monthly subscriptions, and become vulnerable during power or internet outages.

### A.2 Purpose and operating concept

A Raspberry Pi 4 in a small enclosure near the entrance:

1. **Detects intrusion** while armed: two IR reflective sensors on door/window frames detect the movement (opening) of the monitored door or window (DEC-010).
2. **Detects smoke/gas 24/7**, armed or disarmed, with an MQ-2 module.
3. **Sounds distinct local alarms** on a speaker (fire, intrusion, entry warning, key and error beeps) and shows state on a red LED (armed/alarm) and an RGB LED (power source + broker connection).
4. **Is controlled locally** (arm button; 3×4 keypad for the PIN) and **remotely** (Android app over MQTT 5/TLS through the EMQX Serverless broker).
5. **Keeps running on battery** (UPS HAT, 2×18650) when mains fails, and enters a safe state when the battery is nearly empty (DEC-005b).
6. **Tolerates network loss**: every event is stored in a local SQLite outbox and delivered in order when the broker is reachable again (DEC-006).

The **local alarm never depends on the network**. The Pi is the only place where the PIN is validated and where state and history live.

### A.3 Scope boundaries

- One device per home. The Pi and the broker are ready for several homes (DEC-015): each home has its own `home_id`, its own MQTT users and its own ACL rules in one shared EMQX deployment. The implementation and the demonstration use one home (`home1`) and one Android app configured for it (several phones may share it); the app never handles several homes.
- Cloud = broker only: no backend, REST API, cloud database or push service (D-10).
- The MQ-2 is an educational sensor, not a certified smoke detector.
- Postponed and removed features are listed in §B.7 and §H; they are **not** part of the current system and are not shown in the Design presentation (DEC-001, option M1).

---

## B. Requirements and constraints

### B.1 Mandatory course constraints

| ID | Constraint | Source | Status in the design |
|---|---|---|---|
| C-1 | Raspberry Pi board (Raspberry Pi 4 Model B) | Analysis deck slide 8; Project instructions | Met |
| C-2 | Object-oriented C++ | Analysis slide 8 | Met (C++17) |
| C-3 | **SOLID principles** | Professor, confirmed by David (8 Nov) | Met, with evidence map (§F, DEC-009) |
| C-4 | Custom Linux image built with **Buildroot** | Analysis slide 8 | Met (Buildroot 2026.08) |
| C-5 | At least one **Linux device driver** of the group's own (character device, `.ko`) | Analysis slide 8 | Met: `vigil_pwm` (DEC-002). Not yet written |
| C-6 | **PThreads** for multithreading | Analysis slide 8 | Met (5 threads + `main`) |
| C-7 | **UML-based** tools for analysis and design | Analysis slide 8 | Met. Diagram tool rule: draw.io (see Guidelines) |

The official course syllabus was not available; C-1…C-7 come from the Analysis deck and from David. **[UNVERIFIED against the syllabus]**

Non-technical constraints (Analysis slide 9): groups of two, limited budget, deadline at the end of the semester. Professor facts reported by David: SOLID is required; no particular kind of driver is valued more than another; a different approach from previous years is expected.

### B.2 Functional requirements (Analysis deck, slides 5–6)

All requirements of the Analysis remain in force (confirmed by David, 8 Nov).

| ID | Requirement (Analysis wording, shortened) | How the design meets it | Status |
|---|---|---|---|
| FR-01 | **Dual Detection:** monitor movement and smoke/gas hazards | Movement = movement of a monitored door/window, 2 IR sensors (DEC-010); MQ-2 24/7 | Designed |
| FR-02 | **Distinct Alarms:** specific tones for intrusion and fire | Tone sequences in user space played by `vigil_pwm` (DEC-002) | Designed |
| FR-03 | **Flexible Control:** arm/disarm locally (keypad/button) and remotely (app) | Button + keypad; app commands `arm`, `disarm` | Designed |
| FR-04 | **Entry/Exit Delay**, configurable | 60 s exit, 30 s entry (config file); remote arm has no exit delay | Designed |
| FR-05 | **Fire Alarm Silence Period**, configurable | 10 min; smoke ignored during the period; reactivated if smoke persists | Designed |
| FR-06 | **Instant Alerts** for intrusion, hazard, grid failure and restoration | Alerts on topic `alert`, phone notification through the app's foreground service | Designed |
| FR-07 | **Power Resilience:** automatic switch to UPS battery | UPS HAT; INA219 monitoring; LOW_BATTERY and safe state (DEC-005a/b) | Designed |
| FR-08 | **Visual Status:** red LED armed/disarmed (and alarm); RGB LED power source + network connection | Red LED via PWM1; RGB via 3 NPN switches (DEC-007) | Designed |
| FR-09 | **Connectivity Monitoring** of the broker, not only Wi-Fi, shown on the RGB LED | MQTT keep-alive, loss detected in ≤ 60 s (DEC-001 removed the ≤ 2 s Wi-Fi monitor) | Designed |
| FR-10 | **PIN Management:** change the PIN only from the app | `change_pin` command, current PIN required | Designed |
| FR-11 | **Pending Notification Handling:** store undelivered notifications, deliver in chronological order | Outbox = `EVENT_LOG.status/sent_at`; resent in `id` order (DEC-006) | Designed |
| FR-12 | **Event Logging** with timestamp in persistent storage | `EVENT_LOG` in SQLite on the microSD | Designed (limitation: runtime database failure → syslog only, DEC-004) |

### B.3 Non-functional requirements (Analysis deck, slide 7)

| ID | Requirement | How the design meets it |
|---|---|---|
| NFR-01 | **Real-time responsiveness:** sensor events and local commands handled deterministically with minimal delay | SCHED_FIFO threads, PI mutexes, bounded waits, targets in §B.4 |
| NFR-02 | **Availability:** grid ↔ battery switch causes no reset and no interruption | UPS HAT; degraded start; watchdog with state restore (DEC-004) |
| NFR-03 | **Security:** authenticated and encrypted remote communication; PIN validated only on the device and never stored in plain text | MQTT 5 over TLS, per-role ACL, PBKDF2-SHA256 salted PIN hash, shared lockout |

### B.4 Timing and performance targets

| Target | Value | Source |
|---|---|---|
| Sensor event → local alarm output | ≤ 1 s, also under CPU load | Deck slide 85; DEC-008 (AT-22) |
| Key press → beep | ≤ 100 ms | Deck slide 85; DEC-008 (AT-23) |
| Alarm event → phone notification | ≤ 5 s (when connected) | Deck slide 85; DEC-008 (AT-03) |
| Periodic loops | 15 ms (keypad), 100 ms (safety sensors), 1 s (power) without missed periods | DEC-003a; DEC-008 (AT-23) |
| Broker loss detected by the Pi | ≤ 60 s (2 × keep-alive) | D-18 as modified by DEC-001 |
| Battery autonomy (typical load) | ≥ 3 h (≈ 4 h theoretical) | Deck slide 81; DEC-008 (AT-13) |

### B.5 Hardware constraints

- GPIO logic is 3.3 V and **not 5 V tolerant**; 8 mA default drive per pin. No 5 V node may reach a GPIO (basis of DEC-007).
- Two hardware PWM channels: PWM0 on GPIO18 (speaker), PWM1 on GPIO13 (red LED).
- No RTC on the Pi 4: time from NTP plus a saved-date script (D-51).
- UPS HAT: 5 V up to 2.5 A continuous; INA219 at I²C `0x42` gives voltage and current only (no "mains lost" signal).

### B.6 Safety and reliability constraints

- **Fail-loud fire alarm:** once triggered it stays on until a valid keypad PIN silences it; remote disarm is rejected during a fire alarm (D-26, D-30).
- **The local alarm never depends on the network** (D-10, Guide rule 5).
- **Never refuse to start because one part failed:** degraded start with one FAULT alert per component (DEC-004).
- **Speaker protection:** never leave GPIO18 at a DC level; speaker duty ≤ 50 % (enforced by the driver, DEC-002).
- **Unexpected software errors** end in a watchdog reset with the last armed/disarmed state restored (DEC-004).

### B.7 Explicitly excluded from the current scope

| Item | Type | Decision |
|---|---|---|
| Battery percentage (10 % steps) | Postponed, not presented | DEC-001 (M1) |
| Power alerts at boot (POWER_RESTORED "BOOT", POWER_LOST at boot on battery) | Postponed, not presented | DEC-001 |
| Database backup and restore | Postponed, not presented | DEC-001 |
| `get_events` history sync | Postponed, not presented | DEC-001 |
| Reconnection summary notification in the app ("N alerts received") | Postponed, not presented | DEC-001 |
| Wi-Fi loss detection in ≤ 2 s (netlink `LinkMonitor`) | Removed | DEC-001 |
| Thread restart by a supervisor thread | Removed | DEC-001, DEC-003a |
| RGB "fault blink" | Removed | DEC-001 |
| `poweroff` on critical battery | Replaced by the safe state | DEC-005b |
| App: iOS, login, history screen, several homes or choosing a home | Out of scope | DEC-006 (6.4), D-23, DEC-015 (15.5) |
| Cloud backend, REST API, cloud database, Firebase push | Declined | D-10 |

### B.8 Approved divergences from the Analysis

Not shown in the presentation (DEC-013, P4-6); the reasons are kept here and in §G for oral questions.

| Analysis | Design | Decision |
|---|---|---|
| "Starts disarmed" (system-events table, deck A slide 15) | Restores the last ARMED/DISARMED state at boot | DEC-004 (4.1 b) |
| ERD with 3 tables (`PENDING_NOTIFICATION` included) | 2 tables; outbox is a pair of columns in `EVENT_LOG` | DEC-006 (6.1 b') |
| Motion detection by a PIR sensor (system-events table) | Movement of the monitored door/window, detected by IR reflective sensors | DEC-010 (A') |

---

## C. Approved system architecture (overview)

### C.1 Context

```
 Door/window IR ×2 ─┐                         ┌─ Speaker (PWM0, GPIO18) ─┐
 MQ-2 smoke/gas ────┤                         ├─ Red LED (PWM1, GPIO13) ─┤  via /dev/vigil_pwm
 3×4 keypad ────────┤   Raspberry Pi 4B       └─ RGB LED (3 NPN, GPIO)    (custom driver)
 Arm button ────────┤   Buildroot Linux
 UPS HAT INA219 ────┘   one process "vigil"   ── SQLite (microSD): EVENT_LOG + PIN_CONFIG
   (I²C 0x42)            5 pthreads + main     ── /dev/watchdog
                               │
                        Wi-Fi, MQTT 5 over TLS (port 8883)
                               │
                     EMQX Serverless broker (cloud, broker only)
                               │
                  Android app (Flutter, foreground service)
```

Development and tests use a local Mosquitto broker with the same users, ACL and port (D-50).

### C.2 Main components and responsibilities

| Component | Responsibility |
|---|---|
| Sensors and inputs (IR, MQ-2, keypad, button) | Produce digital levels sampled by the Pi |
| UPS HAT + INA219 | Keep the Pi powered; report battery voltage and current |
| `vigil` process | All logic: sampling, decisions, outputs, persistence, MQTT |
| `vigil_pwm.ko` (own driver) | Plays step sequences on the speaker and red-LED PWM channels with kernel timing |
| SQLite database | Event log with outbox state; PIN hash |
| EMQX Serverless | Routes messages between the Pi and the phones; holds retained state and the Last Will |
| Android app | Thin remote control: shows state and events, sends commands, never validates anything |

### C.3 Main data flows

1. **Local alarm path** (no network involved): `SafetySensorsThread` samples IR/MQ-2 every 100 ms → confirmed transition → `Event` on the EventQueue → `AlarmControllerThread` runs `AlarmLogic` → `AlarmOutputs` writes a tone sequence to `/dev/vigil_pwm` and sets the RGB lines → a `CommCommand` is queued for logging/publishing.
2. **Event and alert path:** `CommThread` inserts the event into `EVENT_LOG` as `PENDING` → `OutboxPublisher` publishes pending events in `id` order (≤ 5/s) → marks them `SENT` on PUBACK. Offline, events stay `PENDING` and leave in order after reconnection.
3. **Remote command path:** app publishes on `vigil/<home_id>/cmd` (QoS 1, 30 s expiry) → `CommThread` reads it from the MQTT client (asked at every wake-up, ≤ 100 ms) → `Protocol` validates and parses → `Event` with a request number on the EventQueue → `AlarmLogic` decides → reply, log event and status go back through the `CommQueue` → `CommThread` publishes the response with the app's `request_id` (DEC-025).

### C.4 Concurrency model (summary; detail in §E.1)

Five threads plus `main`: `LocalInputThread` (15 ms), `SafetySensorsThread` (100 ms), `PowerMonitorThread` (1 s), `AlarmControllerThread` (waits on the EventQueue until the next deadline, at most 1 s), `CommThread` (CommQueue). `main` supervises heartbeats and feeds the watchdog. Two queues only: **EventQueue** (all → controller) and **CommQueue** (controller → Comm; `CommThread` asks the MQTT client itself, DEC-025). Rule: **merge threads, never responsibilities** (DEC-003a/b).

### C.5 State management

- All system state (intrusion, fire, power, network, lockout, deadlines, the PIN hash in use and a pending new one) lives in **`AlarmLogic`**, owned by `AlarmControllerThread`. It is pure: no threads, no I/O, time injected. The only exception is the end of a beep played over the warning, which `AlarmOutputs` holds because it knows the tone durations (DEC-019).
- Every domain object belongs to exactly one thread; only the two queues are shared.
- Persistent state: `EVENT_LOG` (events + outbox state) and `PIN_CONFIG`. At boot, `main` reads the last `ARMED`/`DISARMED` event (by `id`) and injects the initial intrusion state (DEC-004, 4.1 b) and the stored PIN hash (DEC-023). The fire side always starts NORMAL (not restored); smoke present when the MQ-2 warm-up ends raises the alarm (DEC-022).

### C.6 Error handling and recovery (DEC-004)

| Failure | Response | What keeps working |
|---|---|---|
| IR1 / IR2 | FAULT(IR1/IR2) once; sensor ignored until reboot | Everything else |
| MQ-2 | FAULT(MQ2) | Everything except fire detection |
| Keypad / button | FAULT(KEYPAD) | Remote disarm. **Limitation:** a fire alarm cannot be silenced until reboot |
| PWM driver | FAULT(SPEAKER) (covers the former PWM_DRIVER) | RGB LED and alerts |
| INA219 | FAULT(POWER_MONITOR) after 3 failed reads in a row (DEC-027) | Everything except mains-failure detection, low battery and safe state |
| Database at boot: corrupt | Kept aside; new database + default PIN + FAULT(DATABASE) + DISARMED | Everything |
| Database at boot: cannot be opened or created | Temporary database in memory + default PIN + FAULT(DATABASE) + DISARMED; the file is not touched (DEC-027) | Everything; events and PIN changes are lost at the next restart |
| Database while running | syslog only; events of that period are lost even if connected (declared double-fault limitation) | Local alarm and the PIN in RAM |
| Broker / Wi-Fi | Not a fault: reconnect forever (exponential backoff up to 60 s with jitter, DEC-025), outbox keeps events, RGB shows the loss | All local functions |
| Unexpected error / hung thread | Error logged; thread stops sending heartbeats; watchdog resets the Pi (15 s); last ARMED/DISARMED state restored | — |

Each FAULT is sent once per component per boot, with no retries (`AlarmLogic` applies this rule, DEC-027). GPIO lines are requested one by one so one failure does not take others down.

### C.7 Why the architecture has this shape

- **One decision maker.** All rules live in one pure class (`AlarmLogic`), so behaviour is deterministic and every rule is unit-testable on a laptop (D-01, D-47, DEC-003b).
- **Threads exist only for timing reasons.** Separate threads are kept where the activation pattern differs (15 ms keypad, 100 ms safety sensors, 1 s power, event-driven controller, blocking I/O in Comm). Responsibilities that used to justify extra threads (outputs, storage, network, supervision) became classes (DEC-003a/b).
- **The local alarm never waits for I/O.** Disk and network work happens only in `CommThread` (SCHED_OTHER); the controller only computes, writes non-blocking driver commands and enqueues.
- **The kernel does only what needs kernel timing.** The driver plays sequences; tone design and output policy stay in user space (DEC-002).
- **Fail-loud, degrade, then reset.** Expected component failures degrade with one FAULT alert; unexpected errors reset through the watchdog and restore the armed state (DEC-004).

---

## D. Hardware architecture

### D.1 Components and availability (9 Nov 2026)

| Component | Reference | Role | Availability |
|---|---|---|---|
| Raspberry Pi 4 Model B | — | CPU (BCM2711, 4× Cortex-A72) | **Owned** |
| microSD 16/32 GB, Class 10 / A1 | — | Boot (FAT32) + rootfs (ext4) + SQLite | **Owned** |
| Breadboard | — | Bring-up | **Owned** |
| Red LED 5 mm diffused | Botnroll 2629 | Armed / alarm indicator | **Owned** |
| RGB LED common anode | CEL03119 (piranha) per Hardware Context **[UNVERIFIED part number]** | Power source + broker status | **Owned** |
| Speaker FoneStar EP-36, 8 Ω, 0.3 W | — | Tones ("Buzzer Module" in old slides) | **Owned** |
| IR reflective proximity sensor ×2 | Model to confirm (SEN10019 drawn on slide 12) | Door/window movement | **Owned** |
| UPS HAT (with 8.4 V charger) | Botnroll 4106 | Backup power, INA219 at `0x42` | To order (week of 9 Nov) |
| 2× Li-ion 18650, 2600 mAh (2S) | Botnroll BAT03005 | Battery | To order |
| Keypad 3×4 | Botnroll 434 | PIN entry | To order |
| Push-button (breadboard + panel) | Botnroll 716 + 1188 | Local arming | To order |
| MQ-2 gas sensor brick | Botnroll 939 | Smoke/gas | To order |
| Passives and board | See D.6 | Interface circuits | To order |
| Commercial plastic enclosure | Bought in a local shop | Housing | To buy (check dimensions) |

### D.2 GPIO allocation

| BCM | Header pin | Function | Configuration | Active level |
|---|---|---|---|---|
| 17, 27, 22, 23 | 11, 13, 15, 16 | Keypad rows 1–4 | Input, internal pull-up | LOW = key in the scanned column |
| 24, 25, 5 | 18, 22, 29 | Keypad columns 1–3 | Output, open-drain, scanned | Driven LOW when scanned |
| 6 | 31 | Arm button | Input, internal pull-up | LOW = pressed |
| 16 | 36 | IR1 (door/window) | Input, bias disabled; external 10 kΩ pull-up + Schottky (DEC-007) | LOW = closed, HIGH = open |
| 20 | 38 | IR2 (door/window) | Same as IR1 | Same |
| 21 | 40 | MQ-2 DO via 10 kΩ / 20 kΩ divider | Input, bias disabled | LOW = smoke/gas |
| 13 | 33 | Red LED, PWM1 (ALT0) | Owned by `vigil_pwm` | HIGH = on |
| 18 | 12 | Speaker, PWM0 (ALT5) | Owned by `vigil_pwm` | — |
| 4, 26, 19 | 7, 37, 35 | RGB red, green, blue → NPN base | Output | **HIGH = on** (DEC-007) |
| 2, 3 | 3, 5 | I²C-1 SDA/SCL → INA219 `0x42` | I²C | — |

Reserved: GPIO0/1 (HAT EEPROM), GPIO14/15 (serial console). Free: GPIO7–12.
**Obsolete pin maps** (never use): red LED on GPIO26; RGB on GPIO4/13/19; "PIR" on GPIO16/20 (Project instructions before this consolidation).

### D.3 Electrical interfaces

| Circuit | Approved design | Decision |
|---|---|---|
| Speaker driver | GPIO18 → 470 Ω → NPN (BC337 or 2N2222A) base, 10 kΩ base pull-down; +5 V → speaker → 33 Ω / 0.5 W → collector; 1N4148 flyback across the speaker; peak ≈ 120 mA; duty ≤ 50 %, pin LOW when silent | D-46 |
| RGB LED | Common anode at +5 V; each cathode → channel resistor (390 Ω R, 220 Ω G, 220 Ω B) → NPN collector, emitter to GND; GPIO → 1 kΩ → base, 10 kΩ base–GND; ≈ 7–8 mA per channel; ≈ 2.6 mA base current per GPIO | DEC-007 (7.1 b) |
| Red LED | GPIO13 → 220 Ω → LED → GND, ≈ 6 mA | D-46 |
| IR sensors | Sensor OUT → Schottky cathode (BAT85 preferred for low leakage; 1N5817 acceptable); anode → GPIO; 10 kΩ GPIO → 3.3 V. Works for open-collector and 5 V push-pull outputs; LOW at the GPIO ≈ 0.3–0.5 V (below V_IL max 0.8 V); 5 V never reaches the GPIO. Sensor supply 5 V | DEC-007 (7.2 b) |
| MQ-2 | 5 V supply (heater ≈ 120–150 mA); DO (LM393, active-low) → 10 kΩ → GPIO21; 20 kΩ GPIO21 → GND; GPIO bias disabled (the internal pull-down would lower the HIGH level) | D-46 |
| Keypad | Rows with pull-ups; columns open-drain (released = high-Z) so two keys cannot short a HIGH column to a LOW one; verify the connector pin order with a continuity tester | Guide §4.3 |
| Arm button | SPST-NO to GND, internal pull-up, debounce 2 reads at 15 ms | Guide §7.2 |
| Boot-safe levels | `config.txt` `gpio=` lines: rows and button input pull-up; IR and MQ-2 input no pull; RGB GPIO4/19/26 output LOW (transistors off); GPIO13/18 output LOW until the driver takes them. **The IR line must change from `pu` to `pn` in the Guide (consequence of DEC-007)** | Guide §12.2 as modified by DEC-007 |

### D.4 Power

- UPS HAT: 5 V regulated to the Pi through the header, up to 2.5 A continuous; 2S Li-ion (6.0 V empty, 7.2–7.4 V nominal, 8.4 V full); charger 8.4 V DC; protections against over-charge, over-discharge, over-current and short circuit.
- INA219 (`/dev/i2c-1`, `0x42`, big-endian registers): calibration `0x05 = 4096`, configuration `0x00 = 0x3EEF`; bus voltage = `(reg 0x02 >> 3) × 4 mV`; current = signed `reg 0x04 × 0.1 mA`.
- **Mains detection** (no hardware signal): current < −100 mA for 3 consecutive 1 s samples → mains lost; > +50 mA for 3 samples → mains back; near 0 mA keeps the previous state. **[UNVERIFIED: sign of the current and thresholds must be checked on the board]**
- **Thresholds (DEC-005a/b):** LOW_BATTERY at ≤ 6.7 V for 3 samples, only on battery, once per outage; **critical ≤ 6.4 V for 3 samples → safe state** (no power-off).
- Initial power state: the first 3 samples decide silently; mains is assumed until then (DEC-005b, 5b.2).
- Power budget (5 V rail): typical ≈ 0.77 A, maximum ≈ 1.64 A (speaker sounding) against 2.5 A. Theoretical autonomy ≈ 4 h typical, ≈ 2 h at maximum load (≈ 19.2 Wh, ≈ 16 Wh usable). Acceptance target ≥ 3 h.

### D.5 Physical assembly (DEC-007, 7.3 b)

1. **Bring-up** on the breadboard, one circuit at a time, to test each peripheral and the driver.
2. **Demonstration build:** an interface board on protoboard (speaker driver, 3 RGB NPNs, MQ-2 divider, IR diodes and pull-ups, screw terminals for the sensor cables) inside a **commercial plastic box bought in a local shop** (decided 9 Nov), with cut-outs for the keypad, panel button, LEDs and speaker, and ventilation slots for the Pi.
3. **Installation:** IR sensors on the door/window frames; MQ-2 high on a wall or the ceiling; cables to the box.

### D.6 Parts still to buy (from DEC-007)

NPN BC337/2N2222A ×4 (+2 spare); 1N4148 ×1 (+1); Schottky BAT85 ×2 (+1); resistors 220 Ω ×3, 390 Ω ×1, 470 Ω ×1, 1 kΩ ×3, 10 kΩ ×7, 20 kΩ ×1, 33 Ω 0.5 W ×1; protoboard; pin headers, screw terminals, Dupont jumpers, multi-core cable; Pi heatsinks; enclosure; plus the main parts marked "To order" in D.1. The purchases are on the critical path of every hardware test.

### D.7 Validation status

**Nothing has been assembled or physically validated yet.** Approved connections are design intent only.

| Check | Purpose | Status |
|---|---|---|
| `i2cdetect -y 1` shows `0x42`; sign of the INA219 current with the charger unplugged | Mains detection | Not done (HAT not bought) |
| HAT cuts its output at full discharge and restores it when the charger returns | **Condition of the safe-state decision (5b.3)**; if it fails, 5b.3 is reopened | Not done |
| IR output type and real LOW level at the GPIO; detection distance to the leaf | DEC-007 (7.2) margin | Possible now (IR owned) |
| GPIO21 HIGH level with the divider (≥ ≈ 2.5 V); MQ-2 threshold with a controlled smoke source | MQ-2 interface | Not done |
| Transistor pinout of the parts bought; speaker volume with 33 Ω; GPIO18 LOW when silent | Speaker driver | Not done |
| RGB fully off with GPIO LOW and during boot | DEC-007 (7.1) | Not done |
| PWM on GPIO18 and GPIO13 with the custom overlay, GPIO19 untouched | Driver | Not done |
| Measured autonomy; time from 6.7 V to 6.4 V | DEC-005a risk (non-linear Li-ion discharge) | Not done |
| Enclosure fits the Pi with the HAT and the interface board | 7.3 | Not done |

### D.8 Hardware limitations

- Only the two instrumented doors/windows are protected; a door already open when arming is detected only after it closes and opens again.
- The MQ-2 also reacts to alcohol vapours and needs a warm-up (60 s default, to be measured); it is not a certified detector.
- Low tones are weak on a 36 mm speaker (tones to be tuned by ear).
- No RTC: timestamps are approximate until NTP syncs after a boot without internet; event order never depends on the clock (it uses `EVENT_LOG.id`).

---

## E. Software architecture

### E.1 Process and threads (DEC-003a, DEC-004 4.5)

One C++17 process, `/usr/bin/vigil`, started by `/etc/init.d/S99vigil` as root (needed for SCHED_FIFO, `/dev/watchdog`, GPIO, I²C and `/dev/vigil_pwm`). Paho also runs its own internal threads.

| Thread | Activation | Priority | Role | Heartbeat timeout |
|---|---|---|---|---|
| `LocalInputThread` | Periodic, 15 ms (absolute-time sleep) | SCHED_FIFO 50 | Keypad scan + arm button | 1 s |
| `SafetySensorsThread` | Periodic, 100 ms | SCHED_FIFO 80 | IR1, IR2 (2-read confirmation, one event per opening) and MQ-2 (5 reads; emits "detected" and "cleared") | 1 s |
| `PowerMonitorThread` | Periodic, 1 s | SCHED_FIFO 50 | INA219 | 3 s |
| `AlarmControllerThread` | Waits on the EventQueue until the next deadline, at most 1 s | SCHED_FIFO 80 | Runs `AlarmLogic`; applies outputs directly (driver + RGB) | 3 s |
| `CommThread` | CommQueue, at most 100 ms (each wake-up also asks the MQTT client) | SCHED_OTHER | SQLite + MQTT (outbox, commands, replies, reconnection) | 10 s |
| `main` | 1 s loop after start-up | SCHED_OTHER | Heartbeats → watchdog; SIGTERM | covered by the watchdog (15 s) |

**Why these priorities.** The fire and intrusion path (SafetySensors → Controller → outputs) shares the top band, because an alarm is only as fast as its slowest stage. Keypad and power are human-speed or slow. Disk and network work is best-effort in SCHED_OTHER, so it can never delay the alarm.

**Accepted trade-offs (DEC-003a).** No thread is activated directly by a hardware edge, and the former FIFO 70 band is gone. IR detection can take up to ≈ 200 ms (two 100 ms samples), irrelevant next to the 30 s entry delay. A failure of one sensor must not stop the sampling of the others.

**Thread base classes (DEC-020).** `WorkerThread` owns the life cycle (`onStart()` → loop of `step()` + heartbeat → `onStop()`), the heartbeat, the error policy and the scheduling request (SCHED_FIFO with `PTHREAD_EXPLICIT_SCHED`; on `EPERM` the thread runs as SCHED_OTHER and `realtime()` is false). The three periodic threads derive from `PeriodicThread`: absolute `clock_nanosleep` on `CLOCK_MONOTONIC`, first tick at once, and a tick that runs late keeps the phase (missed releases are skipped and counted in `overruns()`). The two queue threads derive from `QueueThread<T>`: each step waits until `min(wakeAt(now), now + maxWait)`, with `maxWait` shorter than the heartbeat timeout, handles one item (or the timeout) in `onWake(item, now)`, and a closed and empty queue ends the thread. Each concrete thread is `final`, holds its own values of the table above and calls `stop()` in its destructor. `onStop()` exists at David's own request, for symmetry with `onStart()`.

**Controller (DEC-021).** `AlarmControllerThread` receives the concrete `AlarmLogic` and `AlarmOutputs` by reference from `main`; they belong to the thread from `start()` to `join()`. `onStart()` processes a tick at once, so the restored state and the boot status appear without the first 1 s wait. Each wake-up applies the outputs first and then pushes the commands; a refused status is kept and retried at the next wake-up, a newer status replaces it, and a refused log event is lost. The controller has no `onStop()`.

**Comm (DEC-025).** `CommThread` receives the `IMessageTransport`, `Protocol`, `EventStore`, `PinStore`, `OutboxPublisher` and `ReconnectBackoff` by reference from `main`. No library callback calls our code: each wake-up (≤ 100 ms) handles the link (lost session, attempt result, next attempt), the CommQueue item, at most 8 received commands, one outbox step, and finally the pushes the controller must not miss (network state, `SavePin` answer), which are retried at every wake-up until the EventQueue accepts them. The app's `request_id` stays in a ring of 16 slots; the `Event` carries only its number. A reply while offline is dropped; a command the EventQueue refuses is dropped and logged, never retried.

### E.2 Queues and synchronisation

- **EventQueue** (all threads → `AlarmControllerThread`) and **CommQueue** (`AlarmControllerThread` → `CommThread`) are instances of `BlockingQueue<T>`: fixed capacity, `pthread_mutex` with `PTHREAD_PRIO_INHERIT`, `pthread_cond` on `CLOCK_MONOTONIC` (`pthread_condattr_setclock`), all inside the queue class (DEC-018). Capacities: EventQueue 32, CommQueue 64 (DEC-027). The MQTT library's threads never push to a queue: `CommThread` asks the client (DEC-025, 5).
- **Queue contract (DEC-018).** The capacity is given to the constructor, and the ring buffer is allocated there once. `tryPush()` never blocks: when the queue is full or closed it returns `false`, the new item is not stored, and the queue counts the refusal (`rejected()`). Producers never log a refusal: `syslog()` can block and takes a glibc lock, so it stays out of the real-time threads; `main` logs the growth of `rejected()` once per episode (DEC-021). The producer still decides what a refusal means: the controller retries its latest status, a lost log event stays lost. `SafetySensorsThread` and `PowerMonitorThread` retry their refused events at the next tick (DEC-026), so `rejected()` counts attempts, not lost events. `popUntil(deadline)` waits until an item arrives, the absolute monotonic deadline passes or the queue is closed; `tryPop()` never waits and is used to drain the queue. Both return `std::optional<T>`. `close()` wakes every waiter and refuses later pushes, but the items already queued can still be taken, so the last events before a clean stop still reach `EVENT_LOG`. A consumer must treat "closed and empty" as a stop request. `closed()`, `capacity()`, `highWater()` (the peak number of queued items, for the capacity margin) and `rejected()` (DEC-021) are the only queries. The condition variable is signalled while the mutex is held, so a low-priority producer cannot leave an item queued with the consumer still asleep. Every pthread call is checked: a failure throws `std::system_error` (WorkerThread error policy), and a failed unlock aborts after a syslog entry.
- **Deadline-based waiting (approved mechanism).** The exit delay, entry delay, silence period and lockout are deadlines held as state in `AlarmLogic`, with time injected (`nextDeadline()`). "Restore the warning after a beep" is held by `AlarmOutputs` (`nextRestore()`), which knows the tone durations (DEC-019). The controller waits on the EventQueue until the nearest of the two, at most 1 s (so it can send its heartbeat). This replaces epoll + eventfd + 4 timerfds and keeps immunity to NTP clock steps.
- Each domain object belongs to one thread; only the two queues are shared. No dynamic allocation in the real-time loops.
- `Event` and `CommCommand` are small value types. `Event` carries the PIN digits of PIN events in two `PinDigits` fields (wiped when moved out of the queue and when destroyed, DEC-023) and, for remote commands, `requestRef` (≈ 40 bytes; DEC-025). `CommCommand` is a `std::variant` of small structs (`RecordEvent`, `PublishStatus`, `SavePin`, `Reply`) (replaces the former union-like `OutputCmd`/`StorageCmd`/`NetCmd`).

### E.3 Packages and classes (DEC-003b)

| Package | Classes | Responsibility |
|---|---|---|
| `threads` | `WorkerThread` (abstract); `PeriodicThread`, `QueueThread<T>` (abstract, DEC-020); `LocalInputThread`, `SafetySensorsThread`, `PowerMonitorThread`, `AlarmControllerThread`, `CommThread` | Scheduling only: wait, call components, heartbeat; one error policy (in `WorkerThread`) |
| `logic` (no I/O, time injected) | `AlarmLogic` (coordinates, dispatches Fire first, holds deadlines and the network state field); `IntrusionFsm`; `FireFsm`; `PowerFsm`; `PinGuard` (lockout); `PinHasher`; `OutputPolicy` (state → desired outputs) | Rules |
| `devices` | `DebouncedInput` (4 instances: IR1, IR2, MQ-2, button; parameters: confirmation samples, active level, warm-up, baseline inactive (MQ-2, DEC-022)); `KeypadScanner`; `PinEntry` (`#`, `*`, timeout, at most 8 digits); `PowerSupplyMonitor` (3-sample hysteresis, 6.7 V / 6.4 V) | Turn signals into facts |
| `hw` | `IGpioInput`, `IGpioOutput`, `IPwm`, `IPowerSensor`; `GpioLines` (libgpiod v1), `PwmDevice` (`/dev/vigil_pwm`), `Ina219` (i2c-dev); simulated implementations; `NullDevices` (4 neutral classes for a component that failed, DEC-027) | Hardware access |
| `outputs` | `AlarmOutputs` | Convert desired outputs into driver sequences and RGB line levels |
| `storage` | `Database` (RAII connection; the SQLiteCpp wrapper is hidden behind its header, DEC-024); `EventStore` (events + outbox); `PinStore`; `openStorage()` (start-up procedure, DEC-027) | SQLite |
| `net` | `IMessageTransport` (7 operations); `MqttLink` (Paho 1.3, MQTT 5, TLS; one connection attempt at a time; DISCONNECT 0x04); `Protocol` (JSON via nlohmann, topic and retained choice, command validation; topics built from `home_id`, DEC-015); `OutboxPublisher` (id order, one event in flight, ≤ 5/s, mark SENT); `ReconnectBackoff` (up to 60 s with jitter) (DEC-025); `OfflineTransport` (MQTT not configured, DEC-027) | MQTT |
| `core` | `BlockingQueue<T>`; `Event`; `CommCommand`; `PinDigits`; `PinHash`; `Config` (`AppConfig`, `BrokerConfig`; inih, DEC-027); `HealthMonitor`; `Watchdog` | Infrastructure |

About 55 types in total (35 before the two thread bases of DEC-020, +2 PIN value types of DEC-023, +`StoredEvent` of DEC-024, +`ReconnectBackoff`, `Reply` and the value types `OutMessage`, `InMessage`, `ParsedCommand`, `MqttConfig`, `OpResult` of DEC-025, +`AppConfig`, `BrokerConfig`, `Storage`, the 4 neutral devices and `OfflineTransport` of DEC-027). Fallback **B−** (`AlarmLogic` as one class, ≈ 30 types) is declared but needs a new decision to be used.

**Dependency direction.** `logic` depends on nothing. `devices` and `outputs` depend on `hw` interfaces. `OutboxPublisher` depends on `IMessageTransport`. `storage` depends on `core` and on `logic::PinHasher` (the text form of the PIN hash) (DEC-024). `net` depends on `core` and on `storage` (`StoredEvent`); only `MqttLink.cpp` includes Paho and only `Protocol.cpp` nlohmann; `CommThread` and `OutboxPublisher` depend on `IMessageTransport` (DEC-025). `core/HealthMonitor` depends on `threads/WorkerThread` (heartbeat and `failed()`); only `Config.cpp` includes inih (DEC-027). `main` is the composition root: it builds the real or the simulated implementations (`VIGIL_SIM`) and injects them through constructors.

**Refinements chosen in DEC-003b.** One `DebouncedInput` class replaces separate door, smoke and button classes. The network state is a field of `AlarmLogic` (no rules of its own after DEC-001). Power keeps its own class (`PowerFsm`) because it has rules.

**Concrete on purpose (documented trade-offs; not shown in the presentation, DEC-009 9.3).** `EventStore` and `PinStore` (in-memory SQLite is the test double); `AlarmOutputs` (its dependencies are already abstract); `PinHasher` (a pure computation, tested with the real implementation); `Watchdog` (only `main` uses it; the simulation build gives it no device path and it then does nothing; `HealthMonitor` is pure and testable). The FSMs are `switch` statements over enums, with no State pattern.

### E.4 Behaviour (rules carried over from Guide §6, updated by the decisions)

**Intrusion FSM** — states `DISARMED`, `EXIT_DELAY`, `ARMED`, `ENTRY_DELAY`, `INTRUSION_ALARM`:

| From | Event [guard] | Actions | To |
|---|---|---|---|
| start | boot [last state ARMED] / [otherwise] | no event logged (DEC-004) | ARMED / DISARMED |
| DISARMED | button [no fire alarm] | key beep; start exit deadline (60 s); red LED on; status stays DISARMED | EXIT_DELAY |
| DISARMED, EXIT_DELAY | remote arm [no fire alarm] | cancel exit deadline; reply OK; `ARMED` (REMOTE); status | ARMED |
| EXIT_DELAY | exit deadline [no fire alarm] | `ARMED` (LOCAL); status | ARMED |
| EXIT_DELAY | exit deadline [fire alarm] | stay (the keypad PIN that silences the fire disarms) | — |
| ARMED | `EVT_MOTION_DETECTED` (IR1/IR2) | start entry deadline (30 s); warning tone; remember the sensor; no alert, no log | ENTRY_DELAY |
| ENTRY_DELAY | entry deadline | intrusion tone; red LED flashing; `INTRUSION_ALARM` alert (IR1/IR2); status | INTRUSION_ALARM |
| EXIT_DELAY, ARMED, ENTRY_DELAY, INTRUSION_ALARM | valid keypad PIN (no fire guard) | stop deadlines and tone; LED off; `DISARMED` (LOCAL); status. No separate event for stopping an intrusion alarm (DEC-014) | DISARMED |
| same four | remote disarm [no fire alarm ∧ not locked out ∧ PIN valid] | stop deadlines and tone; LED off; reply OK; `DISARMED` (REMOTE); status | DISARMED |
| DISARMED, EXIT_DELAY, ENTRY_DELAY, INTRUSION_ALARM | motion | ignored | — |
| any state other than DISARMED, or during a fire alarm | button | ignored, error beep (dropped while an alarm sounds) — default G12 | — |

**Fire FSM** — `NORMAL`, `FIRE_ALARM`, `SILENCED`: smoke detected in NORMAL → FIRE_ALARM (fire tone has priority, LED flashing, `FIRE_ALARM` alert `DETECTED`); further smoke ignored; remote disarm → `REJECTED_FIRE_ACTIVE` without testing the PIN; valid **keypad** PIN → SILENCED (tone off, 10 min silence deadline, `ALARM_SILENCED` (FIRE) alert, intrusion FSM → DISARMED); smoke ignored while SILENCED; silence deadline with smoke present → FIRE_ALARM (`REACTIVATED`), without smoke → NORMAL + `HAZARD_CLEARED` alert. There is no FIRE_ALARM → NORMAL transition (fail-loud). The "smoke present" guard uses the state kept from the `SMOKE_DETECTED`/`SMOKE_CLEARED` events (no read from another thread, DEC-003a). Smoke changes are tracked in every state, also in FIRE_ALARM and SILENCED, where they cause no transition. Only the keypad PIN silences a fire. `AlarmLogic` gives every event to `FireFsm` first; `IntrusionFsm` receives `[fire alarm]` as the fire state after that step, and the records come out fire → intrusion → status (DEC-022).

**Power FSM** — `AC_POWERED`, `BATTERY_MODE`, `LOW_BATTERY`, `SAFE_STATE` (DEC-005a/b):

| From | Event | Actions | To |
|---|---|---|---|
| start | first 3 samples | decided silently, no alert; mains assumed until then | AC_POWERED or BATTERY_MODE |
| AC_POWERED | mains lost (3 samples) | `POWER_LOST` alert (details null); RGB battery colour; status BATTERY | BATTERY_MODE |
| BATTERY_MODE, LOW_BATTERY | mains back (3 samples) | `POWER_RESTORED` alert (details null); RGB mains colour; status GRID | AC_POWERED |
| BATTERY_MODE | ≤ 6.7 V, 3 samples | `LOW_BATTERY` alert (details = voltage, e.g. `"6.68 V"`), once per outage | LOW_BATTERY |
| BATTERY_MODE, LOW_BATTERY | ≤ 6.4 V, 3 samples | `SHUTDOWN` alert (details null; PENDING; published if connected); database closed + `sync`; system keeps running; later events go to syslog only | SAFE_STATE |
| SAFE_STATE | mains back (3 samples) | controlled reboot (`sync` + reboot); recovery through the normal boot path (DEC-012, 12.2) | — (reboot) |
| AC_POWERED | voltage events | ignored | — |

**Network state** (field of `AlarmLogic`): starts `NET_LOST`; `EVT_NET_CONNECTED` after CONNACK and the SUBACK of `cmd`, `EVT_NET_LOST` when the session is lost, both from `CommThread` (retried until the EventQueue accepts them, DEC-025); it only changes the RGB colour. The local alarm never depends on it.

**PIN rules** (D-30…D-32, Guide BR-PIN-1…9): one wrong-PIN counter shared by keypad and app; the 5th consecutive wrong PIN starts a 5 min lockout and a `PIN_LOCKOUT` alert (LOCAL/REMOTE); during a lockout no PIN is hashed or compared, not even during a fire alarm; the counter resets after a valid PIN and at the end of the lockout (also at reboot — accepted limitation); PIN = 4–6 digits; stored only as `pbkdf2_sha256$<iterations>$<salt>$<hash>` (20 000 iterations to start, measured so one check takes ≈ 20–50 ms on the Pi), compared in constant time; never logged or published. Keypad entry (default G3): digits buffered (at most 8), `#` submits, `*` clears, 10 s timeout. A valid keypad PIN when nothing is active logs nothing (key beep only). **Checking (DEC-023):** producers send the digits unchecked (`EVT_PIN_SUBMITTED` from the keypad, `EVT_REMOTE_DISARM`, `EVT_CHANGE_PIN`); `AlarmLogic` checks them and only then gives the FSMs an internal `EVT_PIN_CORRECT`; one arriving from the queue is ignored. A length outside 4–6 counts as wrong without a hash. A valid keypad PIN gives a key beep.

**Remote command checks (in order):**

| Command | Order of checks |
|---|---|
| `arm` | fire alarm → `REJECTED_FIRE_ACTIVE`; already ARMED/ENTRY_DELAY/INTRUSION_ALARM → `ALREADY_ARMED`; otherwise `OK` (also from EXIT_DELAY and during SILENCED) |
| `disarm` | fire alarm → `REJECTED_FIRE_ACTIVE`; already disarmed → `ALREADY_DISARMED`; lockout → `LOCKED_OUT` (detail = minutes left); PIN → `OK` / `INVALID_PIN` (counts) |
| `change_pin` | lockout → `LOCKED_OUT`; wrong current PIN → `INVALID_PIN` (counts); new PIN not 4–6 digits → `INVALID_NEW_PIN`; save already pending → `SAVE_FAILED` (`BUSY`); otherwise the new hash is saved by `CommThread` (`PinStore`) and the result comes back as an event; the hash in RAM changes only after a successful save → `OK`, else `SAVE_FAILED`. The hash in RAM changes only after `EVT_PIN_SAVED`; a `SavePin` the CommQueue refuses is a `SAVE_FAILED`; `CommThread` keeps and retries its answer until the EventQueue accepts it (DEC-023) |

**Replies (DEC-025).** Every remote command (`requestRef ≠ 0`) gets exactly one `Reply`, the first command of `AlarmActions` (response → log event → status). The arm reply is read from the state before the FSM step. `LOCKED_OUT` carries the minutes left, rounded up (never 0 while locked). The 5th wrong PIN answers `INVALID_PIN` and starts the lockout. A `change_pin` is answered `OK` / `SAVE_FAILED` only when the save answer arrives (`pendingRef_`); a second one meanwhile answers `SAVE_FAILED` (`BUSY`).

**Faults (DEC-027).** `EVT_FAULT` carries the component in `source`. `AlarmLogic` writes one `FAULT` record per component and boot and changes no alarm state; the detectors may repeat it.

**Output arbitration** (`OutputPolicy`, recomputed after every event): speaker base = fire > intrusion > entry warning > off; key and error beeps are dropped while a fire or intrusion tone sounds and are played over the warning, after which the warning is restored through a deadline (DEC-002). Red LED = flashing during any alarm, on in EXIT_DELAY/ARMED/ENTRY_DELAY, off otherwise; the wrong-PIN blink is dropped while flashing. RGB = green (mains, connected), yellow (mains, lost), blue (battery, connected), magenta (battery, lost); pure red is reserved for the red LED; no fault blink (DEC-001).

**Status snapshot** (published retained on every change, never periodically): `armed_state` = DISARMED (DISARMED, EXIT_DELAY) / ARMED (ARMED, ENTRY_DELAY) / INTRUSION_ALARM; `fire_state` = NORMAL / FIRE_ALARM / SILENCED; `power_source` = GRID / BATTERY; `timestamp`. No `battery_pct` (DEC-001). `AlarmLogic` compares the snapshot with the last one sent and also emits it once after boot, so a stale retained status is replaced after a reboot (DEC-019).

### E.5 Data persistence (DEC-006)

SQLite library linked into the process through the SQLiteCpp wrapper (not a server), database `/var/lib/vigil/vigil.db` on the persistent ext4 partition, opened with `SQLITE_OPEN_FULLMUTEX` and used by one thread at a time (`main` at start-up and shut-down, `CommThread` while running) (DEC-024); `PRAGMA journal_mode=WAL; synchronous=FULL`; busy timeout 2000 ms; times stored as ISO 8601 UTC text, whole seconds (an event carries the time it was written, DEC-024). Two tables:

```sql
CREATE TABLE IF NOT EXISTS EVENT_LOG (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,   -- event_id in every MQTT message
    event_type  TEXT NOT NULL CHECK (event_type IN (
                    'ARMED','DISARMED','WRONG_PIN','PIN_CHANGED','PIN_LOCKOUT','ALARM_SILENCED',
                    'INTRUSION_ALARM','FIRE_ALARM','HAZARD_CLEARED','POWER_LOST','POWER_RESTORED',
                    'LOW_BATTERY','SHUTDOWN','FAULT')),
    timestamp   TEXT NOT NULL,
    details     TEXT NULL,
    status      TEXT NOT NULL CHECK (status IN ('PENDING','SENT')),   -- outbox state (DEC-006)
    sent_at     TEXT NULL
);
CREATE INDEX IF NOT EXISTS idx_event_status ON EVENT_LOG(status, id);

CREATE TABLE IF NOT EXISTS PIN_CONFIG (
    id          INTEGER PRIMARY KEY CHECK (id = 1),  -- single row, never published
    pin_hash    TEXT NOT NULL,
    updated_at  TEXT NOT NULL
);
```

The column set is approved (DEC-006); the DDL above is the one implemented (`pi/src/storage/Database.cpp`, DEC-024). No storage function throws while running: a failure goes to syslog and is reported by the return value (DEC-024, 6). Every event (alert or log event) is inserted as `PENDING` and marked `SENT` on PUBACK. `PENDING_NOTIFICATION` no longer exists. When the database is recreated, `id` starts again at 1; the app therefore drops exact duplicates and orders its list by arrival (DEC-006, 6.2 a). No backup file (DEC-001). The default PIN for a new database is `1234`, fixed in `main.cpp` and stored as a hash (DEC-027).

### E.6 Linux device driver `vigil_pwm` (DEC-002)

- **What stays (D-06, D-07):** platform driver, consumer of `pwm-bcm2835`; own device-tree overlay (GPIO18 = PWM0 ALT5 = speaker; GPIO13 = PWM1 ALT0 = red LED; `compatible = "esrg,vigil-pwm"`); character device `/dev/vigil_pwm`; per-channel hrtimers; mutex for writers; hardware protection (speaker duty ≤ 50 %, output LOW when stopped); `release()` is fail-loud (outputs keep their last state if the application dies; the watchdog then resets the Pi). Never load `pwm-2chan` with it; never enable `dtparam=audio=on`.
- **What changed:** `write()` takes a **sequence of up to 8 steps** `{frequency_hz, duty, duration_ms}` (frequency 0 = silent step) and a **repeat** flag for one channel. The kernel has no built-in patterns and no base/one-shot rule. Tones and the output policy live only in user space (`OutputPolicy`, `AlarmOutputs`). The user space composes "beep over warning": it sends the beep, then re-sends the warning when a deadline expires.
- **Errors:** `EINVAL` (bad size, channel, step count, duty or frequency out of range), `EFAULT`, `EIO` (PWM apply failed), `EINTR`.
- **Kernel facts (RPi kernel 6.12.61, from Guide §8.1):** `pwm-bcm2835` is atomic, so `pwm_apply_atomic()` may be called from the hrtimer callback; `pwm_apply_might_sleep()` in process context; `class_create()` takes one argument; platform `.remove` returns `void`; `MODULE_LICENSE("GPL")` is required.
- **UAPI (DEC-012, 12.4):** at most 8 steps per sequence; a write with 0 steps stops the channel (output LOW); one repeat flag. The exact struct layout is written in the Implementation Guide v2.
- **First technical step:** overlay + `probe()` + one constant tone working on the Pi, as early as possible.

### E.7 Application lifecycle and supervision

**Start-up (`main`, DEC-001/003a/004/005b):**

1. Read `/etc/vigil/broker.conf` (`-c`) and `/etc/vigil/vigil.conf` (`-C`, defaults if missing); `openlog`; `mlockall`; block signals. Validate `home_id` (DEC-015, 15.3): if it is invalid, log it to syslog and do not start the MQTT connection; everything local starts normally, `CommThread` keeps storing events as `PENDING`, and the RGB LED shows the broker as lost. After the configuration is fixed and the service restarted, the pending events are sent in order. `home_id` is checked with `Protocol::validHomeId()`; `main` builds the `MqttConfig` from `broker.conf` and the `Protocol` (DEC-025). The files are read with inih; every problem goes to syslog, naming the key but never its value (DEC-027, 2).
2. Create the EventQueue and the CommQueue.
3. Open `/dev/watchdog` early (15 s timeout).
4. Open `/dev/vigil_pwm` (failure → FAULT(SPEAKER)); request each GPIO line separately (failure → FAULT for that component); open the INA219 (failure → FAULT(POWER_MONITOR)). A component that cannot be opened is replaced by a neutral object (DEC-027, 3). Never refuse to start.
5. Database (`openStorage()`, DEC-027, 7): open + `PRAGMA quick_check`, then load the PIN hash (injected into `AlarmLogic`, DEC-023).
   - **First boot (no file):** `main` creates the directory (mode 700) and the database with the default PIN; no FAULT.
   - **Corrupt:** the file and its `-wal`/`-shm` are renamed to `vigil.db.corrupt-<time>`; new database, default PIN, FAULT(DATABASE), DISARMED.
   - **Cannot be opened or created** (for example a full or read-only card): temporary database in memory, default PIN, FAULT(DATABASE), DISARMED; the file is not touched.
   - **Good, but without a valid PIN:** the default PIN is stored again.
   - While the default PIN is in use, syslog asks for a change at every start.
6. Read the last `ARMED`/`DISARMED` event (by `id`, `EventStore::lastArmEvent()`, DEC-024) → initial intrusion state (DISARMED if the database was recreated). The restore logs no event. The first reading of every `DebouncedInput` is its baseline, so a door already open at boot does not trigger, except the MQ-2: its baseline is "no smoke", so smoke present when the warm-up ends is reported after the normal 5-read confirmation (DEC-022).
7. Start the five threads, consumers first: `CommThread`, `AlarmControllerThread`, then `PowerMonitorThread`, `SafetySensorsThread`, `LocalInputThread` (DEC-012, 12.5).
8. Power state decided silently by the first 3 samples; MQ-2 warm-up (60 s default) runs in parallel, without smoke events.
9. `main` enters its 1 s supervision loop.

**Supervision.** `HealthMonitor` compares every thread's last heartbeat with its timeout (1 / 1 / 3 / 3 / 10 s). All fresh → feed `/dev/watchdog`; otherwise stop feeding and the Pi resets after 15 s. An unexpected error (exception or impossible state) in a thread is logged by `WorkerThread`, the thread stops sending heartbeats, and the watchdog resets the Pi, which comes back in the restored state. There are no thread restarts. A failed thread also sets `failed()`, which `HealthMonitor` checks besides the heartbeat, so the feeding stops at once (DEC-020) and for good. A late thread that recovers before the 15 s is healthy again (DEC-027, 5). `main` also logs, once per episode, the unhealthy thread, the growth of each queue's `rejected()` (DEC-021) and of the `dropped()` of the two sensor threads (DEC-026).

**Clean stop (SIGTERM from `S99vigil`; DEC-027, 6).** `main` receives the signal with `sigtimedwait()`, whose 1 s timeout is also the clock of the supervision. Order: stop the three input and sensor threads → close the EventQueue; the controller handles what is queued and ends → speaker and LEDs off (`main`, through `IPwm` and `IGpioOutput`) → close the CommQueue; `CommThread` stores what is queued and ends → close the broker connection with **DISCONNECT reason 0x04** (`MqttLink::close()`), so the broker publishes the Last Will at once (DEC-025, 12) → close the database → disable the watchdog with the magic character. The watchdog is last, so a stop that hangs ends in a reset. `S99vigil` waits up to 10 s for the process to end, so a restart never runs two copies. Each thread's `onStop()` (added at David's own request, DEC-020) does only cleanup local to that thread.

**Safe state** (≤ 6.4 V): see the Power FSM above; if mains returns before the HAT cuts power, `main` reboots the Pi (DEC-012, 12.2). Reason: with `poweroff`, if mains returned before the battery was empty, the halted Pi could stay off indefinitely (Work Log issue 7). **Condition:** the HAT must cut its output at full discharge and restore it when the charger returns; if the test fails, the decision returns to `poweroff` through a new decision.

### E.8 Configuration parameters

| Parameter | Value | Status |
|---|---|---|
| Home identifier `home_id` | `vigil.conf`, default `home1`; 1–32 characters `[a-z0-9-]` (no `/`, `+` or `#`); used in the topics `vigil/<home_id>/…`; the Pi `client_id` and MQTT username `vigil-device-<home_id>` are derived from it (no longer written in `broker.conf`) | Approved (DEC-015) |
| Exit / entry delay / silence period | 60 s / 30 s / 10 min (`vigil.conf`) | Approved |
| Wrong-PIN limit / lockout | 5 / 5 min | Approved |
| PIN length / entry timeout | 4–6 digits / 10 s | Approved / default |
| Sampling periods | 15 ms keypad + button, 100 ms IR + MQ-2, 1 s INA219 | Approved (DEC-003a) |
| Confirmation | button 2 reads; IR 2 reads; MQ-2 5 reads; INA219 3 samples | Approved |
| MQ-2 warm-up | 60 s | Default — to be measured |
| Low battery / critical | ≤ 6.7 V / ≤ 6.4 V, 3 samples, on battery | Approved (DEC-005a/b) |
| Mains lost / back | current < −100 mA / > +50 mA | Proposal — validate on the board |
| Heartbeat timeouts | 1 / 1 / 3 / 3 / 10 s (LocalInput, SafetySensors, PowerMonitor, Controller, Comm) | Approved (DEC-004) |
| Watchdog | 15 s (bcm2835 maximum) | Approved |
| MQTT keep-alive Pi / app | 30 s / 60 s | Approved |
| Reconnect backoff | Exponential up to 60 s with jitter (wait random in [bound/2, bound]); the bound returns to 1 s only after a session of ≥ 60 s; first attempt immediate; logged once per episode and when the reason changes | Approved (DEC-006 6.3 b, refined by DEC-025 9) |
| Comm polling period | 100 ms (`CommThread::kMaxWait`) | Approved (DEC-025) |
| Command size / `request_id` | ≤ 512 bytes / 1–64 bytes | Approved (DEC-025) |
| Outbox retry after a refusal | 0x97: 1 s; other: 60 s | Approved (DEC-025) |
| `cmd` Message Expiry / app timeout | 30 s / 32 s | Approved / default |
| Outbox pacing | ≤ 5 publishes/s | Approved |
| App event list | last 20 events, arrival order | Approved (DEC-006) |
| PBKDF2 iterations | 20 000 (target 20–50 ms per check) | Default — to be measured |
| Queue capacities | EventQueue 32, CommQueue 64 | Approved (DEC-027); check `highWater()` on the Pi |
| Failed INA219 reads before the FAULT | 3 in a row (3 s) | Approved (DEC-027); not implemented yet (DR-15) |
| Default PIN | `1234` (`main.cpp`) | Approved (DEC-027); change it at installation |
| Database path; times in `vigil.conf` | `/var/lib/vigil/vigil.db`; whole seconds, 1–3600 (exit, entry, silence, MQ-2 warm-up) | Approved (DEC-027) |

---

## F. SOLID design principles

### F.1 How SOLID is applied in this project

- SOLID is a course requirement (C-3) and is applied **pragmatically**: every abstraction must have a concrete benefit (testability on the laptop, real/simulated substitution, isolation of a C API). No abstraction exists only to demonstrate a principle.
- Threads and queues are judged on timing; classes are judged on responsibilities. Rule: **merge threads, never responsibilities** (DEC-003a/b). The old rule "one thread = one class = one responsibility" (D-03, old slide 70) is superseded.
- Every future architectural proposal must include a **SOLID Impact Analysis**: principles involved; whether each is improved, preserved or violated; a better alternative if one exists; trade-offs; defensibility in front of the professor.

### F.2 Evidence map (DEC-009; English text for slide 70)

| Principle | Where | Evidence |
|---|---|---|
| S — Single responsibility | Threads only schedule; `AlarmLogic` decides; `OutputPolicy` owns the output rules; `EventStore` / `OutboxPublisher` / `MqttLink` / `Protocol` | A new tone changes only `OutputPolicy`; a new message format changes only `Protocol` |
| O — Open/closed | `IGpioInput`, `IPwm`, `IPowerSensor`, `IMessageTransport`; `DebouncedInput` configured by parameters; tones as step sequences | New sensor = new `DebouncedInput` instance (plus one FAULT enum value); new tone = new sequence, driver unchanged; simulated hardware = new class, callers unchanged; RGB active level changed by configuration only (DEC-007) |
| L — Liskov substitution | `WorkerThread` subclasses; real and simulated hardware classes | Same contract tests pass on simulated (L1/L2) and real (L3) hardware; one heartbeat and error policy for all threads (no thread restarts) |
| I — Interface segregation | `IGpioInput` / `IGpioOutput` / `IPwm` / `IPowerSensor`; `EventStore` vs `PinStore`; `CommCommand` as small structs | No client depends on methods it does not use; the union-like command structs are gone |
| D — Dependency inversion | `logic` depends on nothing; devices and outputs depend on hardware interfaces; `OutboxPublisher` on `IMessageTransport`; `main` is the composition root | `AlarmLogic` is tested on the laptop with no hardware and injected time |

In the presentation, one short SOLID note appears on the slides where a principle is visible (package/class diagram, IR interface, threads, storage/Comm, driver, test strategy), and slide 70 summarises them (DEC-009, 9.1).

### F.3 Deliberate trade-offs (documented here; not presented, DEC-009 9.3)

| Where SOLID is not applied | Why |
|---|---|
| Alarm rules (FSMs) are `switch` statements over enums; adding an event type edits `AlarmLogic` | The rules change rarely; a State pattern would roughly triple the classes. **Never claim "new event = new EventType value" as OCP evidence** — it is false |
| `EventStore`, `PinStore` without interfaces | In-memory SQLite is a faithful test double |
| `AlarmOutputs` without an interface | Its dependencies (`IPwm`, `IGpioOutput`) are already abstract |
| `PinHasher` without an interface | Pure computation; tested with the real implementation |
| `Watchdog` without an interface | Only `main` uses it; the simulation build gives it no device path and it then does nothing; the decision logic (`HealthMonitor`) is pure |

If the professor asks why one of these classes has no interface, answer with this table.

### F.4 Design patterns actually used (DEC-009, 9.2; English text for slide 68)

| Pattern | Where | Problem it solves |
|---|---|---|
| Producer–Consumer | Input/sensor/power threads → EventQueue → controller; controller → CommQueue → `CommThread` (which asks the MQTT client itself) | Many asynchronous sources, one deterministic decision maker; the controller never blocks on disk or network |
| Monitor Object | `BlockingQueue<T>` (PI mutex + monotonic condition variable) | Thread-safe hand-over without priority inversion; wait until the next deadline |
| Template Method | `WorkerThread`, with `PeriodicThread` and `QueueThread<T>` (DEC-020): wait → step() → heartbeat; one error policy | Same life cycle, heartbeat and error handling for the 5 threads; the bounded wait and the stop on a closed queue written once |
| Pure FSM logic | `AlarmLogic` + `IntrusionFsm`, `FireFsm`, `PowerFsm`, `PinGuard` | Behaviour unit-tested on a laptop |
| Adapter | `GpioLines`, `Ina219`, `PwmDevice`, `MqttLink`, `Database` | Hide C APIs; a libgpiod v1 → v2 change touches one class |
| Composition Root | `main()` builds and injects real or simulated objects | Same code on the Pi and on the laptop |
| Transactional Outbox | `EVENT_LOG.status/sent_at` + `OutboxPublisher` | No event lost between the database and MQTT delivery |
| Watchdog | `main` feeds `/dev/watchdog` only while every heartbeat is fresh | A hung thread or unexpected error resets the Pi; last state restored |

Removed from the old slide 68: Command (union structs), Active Object, Observer (`IEventSink`), Supervisor restarting threads.

---

## G. Decision history

### G.1 Index of the simplification review (8–9 Nov 2026)

All decisions below were approved by David Cardoso in the conversation of 8–9 Nov 2026 (DEC-014 to DEC-016: 14 Nov 2026), except DEC-012, which David delegated to Claude. **[OPEN]** Ana Sofia Cunha's review of them is not recorded.

| ID | Topic | Choice | Status |
|---|---|---|---|
| DEC-001 | Scope of the deliverable | B + M1 (postponed items not presented) | Approved; shutdown item amended by DEC-005b |
| DEC-002 | Device driver strategy | B — generic sequence player | Approved |
| DEC-003a | Concurrency model | B' — 5 threads + main, deadline-based waiting | Approved |
| DEC-003b | Class responsibilities and dependencies | B — merge threads, never responsibilities | Approved |
| DEC-004 | Supervision and error handling | 4.1 b, 4.2 b, 4.3 (FAULT per hardware component + DATABASE at boot), 4.4 a, 4.5 defaults | Approved |
| DEC-005a | Low-battery threshold | 6.7 V | Approved |
| DEC-005b | Remaining power management | 5b.1 c, 5b.2 confirmed, 5b.3 b (safe state), 5b.4 a (DISCONNECT 0x04) | Approved; 5b.3 conditional on a HAT test; **5b.4 replaced by DEC-012 (12.1), which DEC-025 (12) replaced in turn: DISCONNECT 0x04 again** |
| DEC-006 | Remote protocol and app scope | 6.1 b', 6.2 a, 6.3 b, 6.4 a | Approved |
| DEC-007 | Open hardware | 7.1 b, 7.2 b, 7.3 b (+ commercial box) | Approved |
| DEC-008 | Test strategy and acceptance set | 8.1 b, 8.2 B, 8.3 b (method as a note only) | Approved |
| DEC-009 | SOLID evidence map | 9.1 B + notes along the deck, 9.2 b, 9.3 not presented | Approved |
| DEC-010 | Intrusion sensor vs the Analysis "movement" requirement | A' — refine the requirement, keep the 2 IR sensors | Approved |
| DEC-011 | Source of truth and documentation consolidation | Master Context as SSOT; plan F1–F8 | Approved (9 Nov) |
| DEC-012 | Open technical points (delegated to Claude, criterion: simplification) | Planned stop without DISCONNECT; reboot if mains returns in safe state; SHUTDOWN details null; driver UAPI N = 8, empty sequence = stop; consumers start first | Decided 9 Nov under David's delegation; **12.1 replaced by DEC-025 (12)** |
| DEC-013 | Phase 4 presentation decisions | P4-1…P4-11 (71 slides, no annex, no divergence notes, edits only in authorized batches); Gantt not updated | Approved (9 Nov) |
| DEC-014 | Intrusion `ALARM_SILENCED` log event | B — removed; `ALARM_SILENCED` exists only with details `FIRE` (alert) | Approved (14 Nov) |
| DEC-015 | Readiness for several homes | B — Pi and broker ready for several homes (`home_id`, per-home users and ACL); app for one home; 15.1–15.7 | Approved (14 Nov) |
| DEC-016 | App MQTT session handling | 16.1 A — the app subscribes after every CONNACK; 16.2 A — session expiry 7 days requested, the granted value is used | Approved (14 Nov) |
| DEC-017 | `CLAUDE.md` in the repository | Local only — removed from git and ignored (commit `339cdf9`, 18 Nov); `README.md` is the repository entry point | Approved (18 Nov) |
| DEC-018 | `BlockingQueue` contract and implementation | pthread primitives inside the queue; capacity in the constructor; non-blocking `tryPush`; `popUntil` + `tryPop`; `close()` drains; signal under the mutex; every pthread error checked | Approved (28 Nov) |
| DEC-019 | `AlarmLogic` contract (slice 1) | One `handle(event, now)`; returns outputs + commands; status published when the snapshot changes and once after boot; beep-restore deadline held by `AlarmOutputs`; replies postponed to slice 6 | Approved (28 Nov) |
| DEC-020 | Thread base classes (slice 2) | `WorkerThread` + `PeriodicThread` + `QueueThread<T>`; phase kept, overruns counted; SCHED_OTHER fallback on `EPERM`; `noexcept` run with one error policy; lock-free heartbeat; `final` threads stop in their destructor; values in each thread; `wakeAt` + `onWake`; one item per step; `onStop()` at David's own request | Approved (2 Dec) |
| DEC-021 | `AlarmControllerThread` (slice 2) | References to the concrete logic and outputs; tick in `onStart()`; outputs before commands; refused status retried; the queue counts refusals and `main` logs them (amends DEC-018 (7)); outputs turned off by `main`; FAULT(SPEAKER) in slice 7 | Approved (8 Dec) |
| DEC-022 | `FireFsm` and the fire side of `AlarmLogic` (slice 3) | `IntrusionFsm`-shaped `FireFsm`; smoke tracked in every state; MQ-2 baseline inactive; fire first; remote-disarm guard; one `EventLogDetail`; N-15 closed (translate); earliest deadline | Approved (9 Dec); 2b needs Ana's agreement |
| DEC-023 | PIN checking (slice 4) | Digits in the event (`PinDigits`, self-wiping); `AlarmLogic` checks (fire → lockout → hash); OpenSSL PBKDF2; small `PinGuard`; `EVT_PIN_CORRECT` internal only; change_pin with binary `PinHash` and retried save answer; required hash in the constructor | Approved (10 Dec) |
| DEC-024 | Storage (slice 5) | Storage only (`CommThread` moved to slice 6); SQLiteCpp hidden behind the headers; `FULLMUTEX`, one owner at a time; the event time is the write time; `noexcept` function-try-blocks (no exception leaves the storage); `EventStore` `append`/`lastArmEvent`/`pending`/`markSent`; typed `PinStore` (upsert); statements prepared per call; failures forced with `query_only` and `DROP TABLE` | Approved (15 Dec) |
| DEC-025 | MQTT on the Pi (slice 6) | Request number + ring of 16; `Reply` with internal `SAVE_BUSY`; network events retried; no library callbacks (100 ms polling); nlohmann; `Protocol` with `OutMessage`; empty PIN for a bad format; own backoff with jitter and stable-session reset; 7-method transport (CONNACK + SUBACK); one event in flight; DISCONNECT 0x04 (amends DEC-012 12.1); L1 + automatic L2 | Approved (21 Dec) |
| DEC-026 | Retry of refused sensor and power events (DR-12) | The buffers of `SafetySensorsThread` and `PowerMonitorThread` stay (amends DEC-018 (3) and DEC-021 (4, 5) for them); keys, button, PIN and remote commands are not retried; `rejected()` = attempts, `dropped()` = losses | Approved (21 Dec) |
| DEC-027 | `main` (slice 7) | Queues 32/64; `inih`; neutral objects for missing components; `EVT_FAULT` reported once by `AlarmLogic`; `HealthMonitor` + `Watchdog`; `sigtimedwait` and watchdog closed last; fixed default PIN; Ana's classes unchanged | Approved (21 Dec) |

### G.2 Decision records

#### DEC-001 — Scope of the deliverable

- **Problem.** About 12 features had been added during Design beyond the Analysis requirements, all at the same priority. Without a closed scope the specification kept growing (deck from 61 to 88 slides between 2 and 8 Nov).
- **Original design.** Scope = everything in the Implementation Guide.
- **Alternatives.** A — minimum (Analysis requirements only); B — balanced; C — keep everything.
- **Choice: B + M1.** Postponed features are not shown in the Design presentation.

| Category | Items |
|---|---|
| Keep | All Analysis requirements; PIN lockout; second IR sensor |
| Simplify | Watchdog fed only with fresh heartbeats, no thread restarts; LOW_BATTERY and, below the critical threshold, safe state (originally log + sync + poweroff, amended by DEC-005b); degraded start + one FAULT, no RGB blink, no retries; database failure → new database with the default PIN + FAULT |
| Postpone (not presented) | Battery % in 10 % steps; power alerts at boot; database backup/restore; `get_events` history; reconnection summary in the app |
| Remove | Wi-Fi loss detection in ≤ 2 s by netlink (`LinkMonitor`) |

- **Reasons.** Keeps every Analysis commitment plus the cheap, defensible additions; cuts work and presentation volume.
- **SOLID.** L improves (no thread restarts, every subclass honours the `WorkerThread` contract); D improves (no `get_events` → no Network→Storage concrete dependency); S preserved.
- **Consequences.** Wi-Fi loss now detected by the broker keep-alive (≤ 60 s); no remote history; no database backup. The loss of log events generated offline was later solved by DEC-006 (6.1 b').
- **Affected.** Guide §5.4, §6.5, §6.9, §7.1, §7.9, §9.5, §10.4, §10.8, §14, §16, §17; slides listed in the deck change list; GUI document; class diagram.

#### DEC-002 — Device driver strategy

- **Problem.** Output policy lived in three places (kernel, `AlarmLogic`, OutputThread); patterns were fixed in the kernel (changing a tone meant rebuilding the module); the driver is on the critical path of all sound and red-LED output and had not been started.
- **Original design.** `vigil_pwm.ko` with 8 fixed patterns, base + one-shot rule, hrtimer stepping.
- **Alternatives.** A — keep; B — generic sequence player; C — minimal driver (frequency, duty, enable); D — input driver with interrupts, sound and LED through sysfs.
- **Choice: B.** The professor values no particular kind of driver, so the simplest design that keeps kernel timing was chosen.
- **What changes.** `write()` takes up to N steps {frequency, duty, duration} + repeat; no patterns or base/one-shot rule in the kernel; tones and output policy only in user space; user space restores the warning after a beep with a deadline.
- **SOLID.** S improves (`OutputPolicy` is the only owner of output policy); O improves (a new tone is data; driver and UAPI unchanged); L improves (the simulated `IPwm` only "plays a sequence"); I and D preserved.
- **Consequences.** User space must restore the base output after a beep; the controller no longer needs an OutputThread because `write()` returns at once. First technical step: overlay + `probe()` + a constant tone on the Pi.
- **Affected.** Deck slides 65–67, 80; Guide §8.3–8.4.

#### DEC-003a — Concurrency model

- **Problem.** 9 threads, 4 queues, epoll + eventfd + 4 timerfds, `IEventSink`, cross-thread database reads. After DEC-001 and DEC-002 several threads no longer had a reason to exist.
- **Alternatives.** A — 3 threads; B — 6 threads; B' — 5 threads; C — keep 9.
- **Choice: B' with deadline-based waiting** (table in §E.1).
- **Reasons for B' over B.** In B the first IR glitch triggers at once, while B' filters it with 2-read confirmation; B uses the libgpiod event API, where v1 (Pi) and v2 (laptop) differ most; in B' the simulation only returns levels, so it is more faithful.
- **Removed.** OutputThread; Storage/Network split; `IEventSink`; SupervisorThread (role moved to `main`); separate IR and MQ-2 threads; the cross-thread `isSmokePresent()` read; epoll, eventfd and timerfds.
- **SOLID.** Depends on DEC-003b; threads become thin loops; deadlines in logic with injected time remove the dependency on OS timers (D improves). `IGpioInput` loses `waitEdge`.
- **Trade-offs accepted.** No hardware-edge-activated task; no FIFO 70 band; IR detection up to ≈ 200 ms; a failing sensor must not stop the others.
- **Consequences.** Contradiction CON-02 ("any edge" vs "rising edge") disappears.
- **Affected.** Slides 16, 43–48, 54, 56–59, 62–64, 68–69, 77, 80, 85; Guide §5, §6.2, §7.

#### DEC-003b — Class responsibilities and dependencies

- **Problem.** The class model followed "one thread = one class = one responsibility" (D-03, old slide 70). After DEC-003a threads no longer matched responsibilities. Concrete issues: `AlarmControllerThread` held all state and 6 handlers while `AlarmLogic` only had `handle()`; `NetworkMQTTThread` had about six responsibilities; `StorageThread` built alert JSON; concrete dependencies between threads; union-like command structs.
- **Alternatives.** A — classes follow threads (~20 types); B — merge threads, never responsibilities (~35 types); B− — B with `AlarmLogic` as one class (~30); C — maximal SOLID: interface per component, State pattern, handler registry (~50).
- **Choice: B** (packages in §E.3). B− is a declared fallback that needs a new decision.
- **SOLID.** S: threads only schedule; no god classes; output arbitration in one place. O: sensors, tones, real vs simulated hardware, broker; deliberately not the alarm rules. L: `WorkerThread` contract and real/simulated substitutability, checked by the same tests. I: capability interfaces; storage split by client. D: `logic` independent; declared trade-offs (§F.3).
- **Consequences.** Class count stays near 35; what shrinks is threads, queues, inter-thread dependencies and multi-reason classes. The presentation gets three views (concurrency, simplified class diagram by package, full diagram in the annex [superseded by DEC-013, P4-2: no annex; the full diagram is shown on 2 detail slides]). Names change, which conflicted with the Guide rule "keep the names" (CON-08, resolved by DEC-011).
- **Affected.** Slides 16–23 (responsible thread), 43–46, 68, 70, flowcharts; Guide §3.2, §5.4–5.5, §5.7, §7; "Class Diagrams for Slides (PlantUML)" superseded.

#### DEC-004 — Supervision and error handling

- **Problem.** State after a reboot, handling of unexpected errors and degraded behaviour per component were undefined; the error-handling slide had inconsistencies (CON-06: "database rebuilt", "IR or MQ-2 stuck" without any stuck-sensor detection, supervisor restarts).
- **Original design.** Always start DISARMED (Analysis slide 15, Guide G10); supervisor restarting threads; FAULT for 6 components with retries; database backup, restore and RAM outbox.
- **Choices.**
  - **4.1 b — restore the last ARMED/DISARMED state** at boot (ARMED, ENTRY_DELAY and INTRUSION_ALARM return as ARMED; others as DISARMED; DISARMED if the database was recreated; no event logged; first sensor reading is the baseline, **except the MQ-2: amended by DEC-022 (2b)**). ≈ 30–40 lines, 3–4 tests. **Diverges from the Analysis** (reason prepared for oral questions, not shown; DEC-013, P4-6).
  - **4.2 b — unexpected errors:** log, stop heartbeats, watchdog reset; policy only in `WorkerThread`. Expected device errors follow 4.3.
  - **4.3 — FAULT only for hardware components (IR1, IR2, MQ2, KEYPAD, SPEAKER, POWER_MONITOR) + DATABASE at boot; runtime database failure → syslog only; broker loss is not a fault.** Once per component per boot, no retries; each GPIO line requested separately. ≈ 95–110 lines, 8–10 tests. (David first asked about removing FAULT completely, then proposed FAULT only for components; this was adopted.)
  - **4.4 a — MQ-2 failure is signalled only by the FAULT alert** (no local chirp).
  - **4.5 — heartbeat timeouts** 1 / 1 / 3 / 3 / 10 s; watchdog 15 s, disabled on clean stop (magic close).
- **SOLID.** D preserved (initial state injected by `main`); L reinforced (one error policy in `WorkerThread`); devices only report faults as events; no `IErrorHandler`.
- **Accepted risks.** ≈ 1–2 min without full protection during a reboot (watchdog + boot + MQ-2 warm-up), to be measured; alerts lost during a runtime database failure; with a broken keypad a fire alarm cannot be silenced until reboot; a broken MQ-2 with no network is not visible locally; lockout counter resets on reboot; `event_id` restarts with a new database (handled by DEC-006, 6.2 a).
- **Affected.** Slides 33, 49, 53, 64, 86; Guide §6.8, §7.1, §14; GUI document (FAULT texts).

#### DEC-005a — Low-battery threshold

- **Problem.** With M1 the battery percentage is no longer presented, so "≤ 30 %" made no sense.
- **Choice.** LOW_BATTERY at **≤ 6.7 V for 3 consecutive samples, only on battery**; critical stays at 6.4 V.
- **Risk.** "30 % ≈ 6.7 V" came from a linear mapping; Li-ion discharge is not linear. Measure the time between 6.7 V and 6.4 V in the autonomy test.

#### DEC-005b — Remaining power management

- **Choices.**
  - **5b.1 c** — only LOW_BATTERY carries a value (the voltage, e.g. `"6.68 V"`); POWER_LOST and POWER_RESTORED have `details` null.
  - **5b.2 confirmed** — the first 3 samples silently decide mains or battery at boot; mains assumed until then.
  - **5b.3 b — safe state, no power-off** (replaces the DEC-001 power-off item, reopened with David's authorization because of Work Log issue 7: a halted Pi may not restart when mains returns). ≈ 15–20 lines. **Condition:** verify that the HAT cuts and restores its output; if not, return to power-off through a new decision.
  - **5b.4 a — planned stop sends DISCONNECT with reason 0x04** ("Disconnect with Will Message") so the broker publishes the Last Will at once; on battery exhaustion the Last Will arrives by keep-alive (≈ 45 s). ≈ 2–5 lines, 1 test with Mosquitto.
- **Original design.** Battery % in alerts; power alerts at boot; coordinated power-off with "offline" + reason and DISCONNECT 0x00.
- **SOLID.** Neutral: `PowerFsm` produces "enter safe state"; `CommThread` closes `EventStore`; DISCONNECT 0x04 lives inside `MqttLink`.
- **Consequences.** In safe state the batteries discharge until the HAT protection cuts; the app can no longer show the reason for "offline" (LOW_BATTERY and SHUTDOWN give the context).
- **Superseded in part.** The 5 Nov laptop prototype reported that Paho C++ did not pass the 0x04 reason code to the broker. 5b.4 was therefore replaced by DEC-012 (12.1): the planned stop closes the connection without any DISCONNECT, which makes the broker publish the Last Will at once. The cause was found on 21 Dec (DEC-025): Paho ignores the reason code when the disconnect options are built as v3; with `disconnect_options::v5()` 0x04 works (verified with Mosquitto), so DEC-025 (12) restored 5b.4 a.

#### DEC-006 — Remote protocol and app scope

- **Problem.** Log events generated offline were lost (no `get_events`); `event_id` restarts with a recreated database; app scope and reconnection rule to confirm.
- **Original design.** Only alerts in the outbox (`PENDING_NOTIFICATION`); app ordered and de-duplicated by `event_id`; two reconnection rules (backoff, and every 5 min for authentication errors).
- **Choices.**
  - **6.1 b' — every event goes through the outbox, which becomes two columns of `EVENT_LOG`** (`status`, `sent_at`); `PENDING_NOTIFICATION` removed (3 → 2 tables, **divergence from the Analysis ERD**; reason prepared for oral questions, not shown — DEC-013, P4-6); `Protocol` picks the topic (`alert` or `event`) from the event type; ≈ 20–30 fewer lines.
  - **6.2 a — the app drops exact duplicates (full message) and orders its list by arrival**; protocol unchanged; ≈ 10–15 Dart lines.
  - **6.3 b — one reconnection rule:** backoff 1 → 60 s for every failure, logged once per episode.
  - **6.4 a — reduced app scope** (§I.7).
- **SOLID.** S improves (`OutboxPublisher` has one sending policy, `Protocol` chooses the topic, `EventStore` has fewer methods); no new abstractions.
- **Risks.** ERD differs from the Analysis; the foreground service with MQTT in a separate isolate remains the riskiest part of the app (prototype early).

#### DEC-007 — Open hardware

- **Choices.** **7.1 b** — one low-side NPN per RGB cathode, anode at 5 V, GPIO HIGH = on (resolves CON-03; the deck already had this circuit, the Guide and Hardware Context did not). **7.2 b** — universal IR interface: Schottky in series + external 10 kΩ pull-up to 3.3 V (works for open-collector and 5 V outputs; measurement still needed). **7.3 b** — breadboard bring-up, then a protoboard interface board in an enclosure; IR on frames, MQ-2 high; **enclosure = commercial plastic box from a local shop** (David, 9 Nov).
- **Main alternatives rejected.** Direct GPIO sink for the RGB (5 V node at a GPIO, red channel not fully off, LEDs lit while GPIOs float at boot); deciding the IR circuit only after measuring (blocks the schematic); breadboard-only demonstration (fragile) or a custom PCB (time).
- **SOLID.** Neutral; active levels are parameters (O example).
- **Consequences.** Purchase list in §D.6; purchases on the critical path; IR LOW margin to measure.

#### DEC-008 — Test strategy and acceptance set

- **Problem.** ≈ 75 tests in 10 slides with no ID, objective, level or link to requirements; ≈ 12 invalidated by decisions; missing tests for new behaviour; real-time targets without a method; the Revision Plan proposed ≈ 110 tests.
- **Choices.** **8.1 b** — 3 levels (L1 laptop unit, L2 laptop integration, L3 Raspberry Pi). **8.2 B** — 1 strategy slide + 24 acceptance tests (ID · Objective · Stimulus · Expected result · Level · Req.); full catalogue in the report (DEC-013, P4-2). **8.3 b** — software timestamps + external measurement, **kept as a note only**: the presentation shows targets and load conditions, without instruments or laboratory references.
- **SOLID.** Tests are the evidence for D (logic without hardware) and L (same contract tests on simulated and real implementations).
- **Consequences.** Test slides 10 → 5; Guide §16 and §19 to update; the Revision Plan's extra rows and "Method" column are superseded. Detail in §K.

#### DEC-009 — SOLID evidence map

- **Problem.** Old slide 70 had claims made false by the decisions, and one claim that was already false ("new event = EventType value"); slide 68 listed four patterns that no longer exist; nothing said how to verify the claims.
- **Choices.** **9.1 B** — evidence map (Principle · Where · Evidence) **plus short SOLID notes along the presentation**; **9.2 b** — patterns slide with only the 8 patterns that exist; **9.3** — where SOLID is not applied is **not presented** (reasons kept in DEC-003b and §F.3 for oral answers).
- **Consequences.** Slides 68 and 70 rewritten; about 6 notes; the simplified class diagram must show every name the map uses; the map doubles as a code-review checklist (Guidelines).

#### DEC-010 — Intrusion sensor and the Analysis "movement" requirement

- **Problem.** The Analysis requires "monitor movement" and its event table names a PIR sensor; the design uses 2 IR reflective sensors on doors/windows, with no justification in the deck and `EVT_MOTION_DETECTED` still named after motion.
- **Alternatives.** A — rewrite the requirement and rename events; A' — refine the requirement without changing it; B — add one PIR to the 2 IR; C — replace the IR with a PIR.
- **Choice: A'** (after David clarified that the goal is to detect the movement of the door/window and that only the 2 IR are kept). The requirement wording stays; in the design "movement" = movement of a monitored door/window leaf (closed = LOW, open = HIGH, closed → open transition confirmed in 2 reads); the event keeps the name `EVT_MOTION_DETECTED` (source IR1/IR2) for traceability; app text "Intrusion – door/window moved (IR1)"; one justification line in the deck [superseded by DEC-013, P4-6: not shown; the reason is prepared for oral questions].
- **Defence.** Detection at the entry point before the intruder is inside (consistent with the entry delay); no false alarms from pets, heat or sunlight; < 2 ms response without a PIR blocking time or warm-up. Likely question "why not a reed switch?": available hardware, contactless; a reed switch would plug into the same `DebouncedInput` with no code change.
- **Declared limitations.** Only the two instrumented doors/windows; a door open at arming is detected only after it closes and reopens.
- **Consequences.** No hardware change; CON-19 ("object in front of IR") resolved.

#### DEC-011 — Source of truth and documentation consolidation

- **Problem.** CON-08: the Implementation Guide (§0.1, §2.2) and the repo `CLAUDE.md` declared the Guide authoritative and forbade redesign, while ten approved decisions changed the design. CON-01: the Project instructions described an even older design. 13 overlapping design documents, two diverging copies of the Guide, a 61-slide deck in the Project while the current deck has 88 slides.
- **Choice (approved 9 Nov, recommendations F1–F8).**
  - This document is the SSOT; precedence in §0.1.
  - The repository `~/VigilSystem` is the canonical copy; the Claude Project holds a mirror with the same paths (`VigilSystem/…`).
  - Superseded documents are archived in the repo (`docs/archive/`, with a banner) and removed from the Project, each removal confirmed by David.
  - The Implementation Guide gets a banner and a section-validity map now; a v2 rewrite follows in approved batches.
  - The Portuguese decision log is archived once its content is here.
  - The earlier standing authorization to update the decision log automatically is **revoked**: Claude proposes documentation changes as soon as a decision is complete and applies them only with approval.
  - DEC-005b 5b.4 recorded as open; later decided by DEC-012 (12.1).
  - The global working rules are re-drafted for approval (the original list was lost).
  - A hardware specification v2 is kept as its own document, summarised in §D.

#### DEC-012 — Open technical points decided under delegation

- **Context.** On 9 Nov David approved the Master Context draft and delegated to Claude the open technical points, with simplification as the criterion ("aprovo que decidas tu tendo em conta a simplificação do projeto"). David may revert any of them.
- **12.1 Planned stop (replaces DEC-005b 5b.4 a).** On SIGTERM the application does **not** send an MQTT DISCONNECT: it closes the network connection (or simply exits). MQTT 5 requires the broker to publish the Will Message when the connection closes without a DISCONNECT packet, so the app shows "offline" at once. The Will Delay Interval stays 0.
  - Why: no code, no dependence on Paho passing reason 0x04 (prototype evidence), same visible result.
  - Rejected: keep 0x04 (feasibility doubtful); retained "offline" + DISCONNECT 0x00 (brings back a message and code removed by DEC-005b).
  - Verification: AT-15 with Mosquitto and with EMQX.
  - **Replaced by DEC-025 (12), 21 Dec 2026:** destroying a connected Paho client sends DISCONNECT 0x00, so "without DISCONNECT" is not possible; the planned stop sends DISCONNECT 0x04.
- **12.2 Mains returns while in SAFE_STATE.** `main` performs a controlled reboot (`sync()` + `reboot(RB_AUTOBOOT)`); the system recovers through the normal boot path (state restore, DEC-004; silent initial power state, DEC-005b).
  - Why: one recovery path (the same as after a watchdog reset); no "reopen the database" path.
  - Trade-off: ≈ 1–2 min without full protection (boot + MQ-2 warm-up) in a rare situation; no POWER_RESTORED alert after that reboot (the app sees SHUTDOWN, then "online" again).
- **12.3 `SHUTDOWN` alert `details` = null.** It has a single cause; consistent with 5b.1 c (only LOW_BATTERY carries a value).
- **12.4 Driver UAPI.** At most **8 steps** per sequence (the longest planned sequence, the wrong-PIN blink, has 6); a write with **0 steps stops the channel** and leaves the output LOW; one repeat flag per sequence. The exact struct layout goes into the Implementation Guide v2.
- **12.5 Thread start order.** Consumers first (`CommThread`, `AlarmControllerThread`), then producers (`PowerMonitorThread`, `SafetySensorsThread`, `LocalInputThread`). The queues already exist before any thread starts; this order only avoids events waiting without a consumer.
- **SOLID.** Neutral; 12.1 removes a dependency of `MqttLink` on a library feature.
- **Affected.** §E.4, §E.6, §E.7, §I.4, §I.5, §N.1; deck slides 30, 32, 40, 51, 64, 65; AT-12 (optional extra case) and AT-15.

#### DEC-013 — Phase 4 presentation decisions

- **Problem.** After DEC-001…DEC-012 the 88-slide deck had to be restructured: order, annex, slide count, how divergences from the Analysis are shown, and who edits slides and diagrams.
- **Decisions (David, 9 Nov 2026; full table in `docs/presentation/DESIGN_DECK_CHANGES.md` §2).**
  - **P4-1 A** — keep the current order; apply only the decided changes.
  - **P4-2 A** — no annex; nothing is moved out of the deck. Consequences: the full class diagram stays in the deck (simplified overview + 2 detail slides by package); the full test catalogue goes to the report (allowed by DEC-008, 8.2).
  - **P4-3** — hardware specification (old 6–11) and interface tables (old 16–23) condensed from 14 to **8 slides**: 3 specification slides + 5 interface slides, two related interfaces per slide when they share a thread or a driver. This was Claude's interpretation of "4 seems too few"; David confirmed it.
  - **P4-4** — keep all 17 data and communication slides (old 26–42), updated.
  - **P4-5 A** — one flowchart per slide.
  - **P4-6** — divergences from the Analysis are **not shown**: no summary slide and no justification lines. The reasons stay in §B.8 and §G for oral questions.
  - **P4-7 B** — one end-to-end walkthrough slide.
  - **P4-8 B** — Claude drafts the `.drawio` diagrams (with SVG and PNG exports); the team reviews and adjusts them.
  - **P4-9 C** — Claude edits text and tables, the team does layout and images; Claude acts **only when David authorizes a batch, and only on the slides named in it**.
  - **P4-10 B** — the connectivity LED FSM slide is removed; the RGB colour table and the network state go to the RGB interface slide.
  - **P4-11 B** — GUI: states table + one mock-up slide.
  - **Gantt** — not updated; the slide is kept as it is.
- **Result.** 71 slides, no annex (88 − 3 − 3 − 1 − 4 − 2 − 5 + 1 = 71).
- **SOLID.** Neutral (presentation only). The six SOLID notes of DEC-009 go on the slides listed in the change plan §3.3.
- **Affected.** §B.8, §J, §K.2, §L.4, §L.5, §M; Guidelines §7; `DESIGN_DECK_CHANGES.md` (P4-3 marked confirmed, §9 marked applied).

#### DEC-014 — Intrusion `ALARM_SILENCED` log event

- **Problem.** A valid keypad PIN during an intrusion alarm logged `DISARMED (LOCAL)` and then `ALARM_SILENCED (INTRUSION)` (D-41). (1) The second event repeats the first: an intrusion alarm has no silence period, so `INTRUSION_ALARM` followed by `DISARMED` already says that the alarm was stopped. (2) The name suggests a silence period like the fire one, which caused confusion during the review of the log-event slides (14 Nov). (3) It was ambiguous whether a remote disarm also logged it: the remote-disarm row of §E.4 said "as above", while Implementation Guide §6.6 said keypad only.
- **Current solution (before this decision).** §E.4: "from INTRUSION_ALARM also `ALARM_SILENCED` (INTRUSION)"; §I.4: `ALARM_SILENCED` on topic `event` with details `INTRUSION`; order when one keypad PIN stops both alarms: `DISARMED` → `ALARM_SILENCED (INTRUSION)` → `ALARM_SILENCED (FIRE)`. It was a Design addition: the Analysis (deck A, slide 15, PIN Submission) only says that a correct PIN "silences the active alarm… and notifies the app".
- **Alternatives.** A — keep it and clarify the remote case in §E.4; B — remove it, keep `ALARM_SILENCED` only for `FIRE`.
- **Decision: B** (David, 14 Nov 2026) — Status: approved.
- **What changes.** Stopping an intrusion alarm (keypad or app) logs only `DISARMED` (LOCAL or REMOTE). `ALARM_SILENCED` exists only with details `FIRE`, on topic `alert`. When one keypad PIN stops both alarms, the order is `DISARMED` (`event`) → `ALARM_SILENCED (FIRE)` (`alert`). The `EVENT_LOG` CHECK list does not change (the fire version still uses `ALARM_SILENCED`).
- **SOLID.** Neutral: one action less in `IntrusionFsm` and one value less for `Protocol`; no abstraction changes.
- **Consequences.** One event type/detail combination less to implement and test; the remote-disarm ambiguity disappears; the app list shows "Intrusion alarm" then "Disarmed" instead of an extra "Intrusion alarm silenced" line. No Analysis requirement is affected (FR-12 Event Logging is still met by `DISARMED`).
- **Affected.** §E.4 (Intrusion FSM rows for keypad PIN and remote disarm), §I.4 (event table), §G.3 (D-41), §H (row 25), §J.1 (DR-8). Deck: Log Events (2/2) (new 29), Real-Time Alerts (1/3) note of Fire Alarm Silenced (new 25), and any slide that shows the event (Intrusion FSM 43, PIN Validation flowchart 48, GUI 62–63 — to be checked). Implementation Guide §6, §7 event table, §10.4/§10.7, app texts table, §16 and §17 (marked as removed, 14 Nov); `DESIGN_DECK_CHANGES.md` v1.2 (§3.1, §5, §8).
- **Sources.** Conversation of 14 Nov 2026 (review of the log-event message specification).

#### DEC-015 — Readiness for several homes

- **Problem.** David wants the system ready to serve more than one home, although only one home is implemented. The topic tree already has a home level (`vigil/home1/…`, D-40) and the Pi `client_id` already contains the home, but `home1` was fixed in the ACL and the documents, and one `vigil-device` user and one `vigil-app` user were shared by everyone: with two homes, any app could command any home and any Pi could publish as another home.
- **Current solution (before this decision).** One home, one device (§A.3); users `vigil-device` / `vigil-app` with 12 ACL rules for `home1` + deny-all (D-20); several homes out of scope for the app (DEC-006 6.4, D-23).
- **Alternatives.** A — keep one home and only mention the home level of the topics; B — Pi and broker ready for several homes, app for one home; C — full multi-home (the app chooses among homes, provisioning, a new subscription scheme because of the limit of 10 subscriptions per client).
- **Decision: B** (David, 14 Nov 2026) — Status: approved. Sub-decisions:
  - **15.1 A** — a design decision of the team (David), not a course requirement; §B.1 does not change.
  - **15.2** — key `home_id` in `vigil.conf`, default `home1`, 1–32 characters `[a-z0-9-]` (never `/`, `+` or `#`, which would break topics and ACL matching). `Protocol` builds the topics `vigil/<home_id>/…`; the Pi `client_id` and MQTT username `vigil-device-<home_id>` are derived from it.
  - **15.3 C** — invalid `home_id` at start-up: the local system starts normally; the MQTT connection is not started; the error goes to syslog; events stay `PENDING` (consistent with DEC-004: never refuse to start; the local alarm never depends on the network).
  - **15.4 A** — two MQTT users per home, `vigil-device-<home_id>` and `vigil-app-<home_id>`, each with explicit username rules (12 rules per home), deny `#` for everyone as the last rule. EMQX placeholders (`${username}`) were rejected: a placeholder must replace a whole topic segment, so it can serve only one of the two roles, and Serverless supports no external authorization.
  - **15.5** — the app is configured for one home: `home_id`, username and password in its `broker.json` (git-ignored). No home selection and no screen for it; several homes stay out of scope for the app.
  - **15.6** — the slides keep `home1` in topics and examples (the change is not visible at slide size and changes nothing in the flows); every new document, diagram and code uses `<home_id>`.
  - **15.7** — AT-16 gains one case: credentials of home A can neither publish nor subscribe on home B's topics (L2: Mosquitto with `home1` and `home2`; L3: EMQX). No new acceptance test; the deck row of AT-16 stays as it is (15.6); the case is in the full catalogue of the report.
- **SOLID.** O improves: a new home is configuration (one `home_id`, two users, 12 rules), with no code change. S preserved: only `Protocol` knows the topic layout; `MqttLink` only uses the derived `client_id` and username. No new abstraction.
- **Consequences.** Homes are isolated by credentials and ACL in one shared EMQX deployment (the deployment keeps the name `vigil-home1`). Each extra home costs broker quota; the free-tier share per home (≈ 13 % for one Pi and two phones) is an estimate, so no number of supported homes is claimed. The EMQX Serverless limits on users and ACL rules are not verified (N-13). The test broker, the EMQX rules and the configuration examples must be updated in an implementation batch (DR-9).
- **Affected.** §A.3, §B.7, §C.3, §E.3, §E.7, §E.8, §G.3 (D-20, D-40), §I.1–§I.3, §I.7, §I.8, §J.1 (DR-9, DR-10), §K.2 (AT-16), §L.5, §M.1, §N.1 (N-13), Appendix B. Implementation Guide validity box (§10, §11, §13). `DESIGN_DECK_CHANGES.md` v1.3 (§3.6: slides unchanged). Repository configuration: `cloud/emqx/acl-rules.md`, `cloud/mosquitto/acl` and `passwd`, `cloud/README.md`, `cloud/emqx/emqx.env.example`, `cloud/test-broker.sh`, `buildroot/overlay/etc/vigil/broker.conf.example`, and the files in `secrets/` (DR-9).
- **Sources.** Conversation of 14 Nov 2026 (EMQX subscribe model; readiness for several homes). EMQX Cloud documentation on authorization placeholders and Serverless limitations (consulted 14 Nov 2026).

#### DEC-016 — App MQTT session handling

- **Problem.** While the sequence diagrams were updated (14 Nov), two points of the app connection were not fixed by the documents: (1) whether the app subscribes on every connection or only when the broker has no session for it; (2) what happens with the session expiry the app requests. The analysis also confirmed how the broker works: it pushes every message to all sessions whose subscription matches (no client polls); it stores a client's subscriptions and up to 1000 queued QoS 1 messages in its session until the session expires; retained messages are stored per topic. The Pi keeps no session (Clean Start = 1, Session Expiry = 0): it subscribes again after every CONNACK, and a command sent while it is offline is discarded (the app times out).
- **Current solution (before this decision).** §I.2: app Clean Start 0, session expiry "maximum accepted (7 days requested)"; subscriptions listed, with no rule for reconnection. Implementation Guide §10.2 already said to read the granted value back from CONNACK.
- **16.1 Subscription on reconnection.** A — subscribe after every CONNACK; B — subscribe only when CONNACK has Session Present = 0; C — leave it to the implementation.
  - **Decision: A** (David, 14 Nov 2026) — Status: approved. David first chose B and then reverted to A for simplicity, after Claude reported a problem of B: if Android stops the app process while the broker keeps the session, the app reconnects with Session Present = 1, does not subscribe, receives no retained state and has no status to show until a change arrives. B also depended on `mqtt5_client` exposing Session Present (not verified) and added a second path to test.
  - With A the app always receives the retained `status` and `connection` after connecting; subscribing again over a kept session is harmless; the cost is one SUBSCRIBE per connection.
- **16.2 Session expiry.** A — request 7 days and use the value granted in CONNACK; B — request the maximum (never expire); C — request less (e.g. 2 hours).
  - **Decision: A** (David, 14 Nov 2026) — Status: approved. B was rejected because sessions of phones that no longer use the app would stay on the broker and queue alerts (disconnected sessions count as sessions in EMQX; quota effect not verified); C because a phone offline longer than the expiry would lose the queued alerts.
  - The maximum value EMQX Serverless grants to MQTT 5 clients is not verified (N-14). When a session expires, the alerts queued in it are lost; the app then starts a new session.
- **SOLID.** Neutral (protocol behaviour of the app; no class changes).
- **Consequences.** Diagrams D6–D9 (slides 31–34) show this behaviour. No change to the Pi.
- **Affected.** §G.1, §I.2, §I.5, §N.1 (N-14).
- **Sources.** Conversation of 14 Nov 2026 (sequence diagram review; EMQX Cloud documentation on persistent sessions, offline message queues and session expiry, consulted 14 Nov 2026).

#### DEC-018 — `BlockingQueue` contract and implementation

- **Problem.** §E.2 fixed the queue's mechanisms (PI mutex, monotonic condition variable, fixed capacity) but not its contract: what happens when the queue is full, how a consumer waits and drains, how threads stop, how errors are reported. The 23 Nov prototype outside the repository (`~/Embedded`, DR-11) also signalled after unlocking and offered relative waits.
- **Current solution.** §E.2 bullet 1 only; the repository file was an unfinished draft (commit `922964f`).
- **Decision (David, 28 Nov 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Primitives | Raw `pthread_mutex_t` (`PTHREAD_PRIO_INHERIT`) and `pthread_cond_t` (`CLOCK_MONOTONIC`) inside the queue | Only option that meets §E.2 with no extra types. Rejected: `PiMutex`/condvar wrappers (+2 types for one user; `std::condition_variable_any` holds an internal mutex without PI); `std::mutex` (no PI) |
  | 2 | Capacity | Constructor argument; `std::vector` resized once | Keeps the name `BlockingQueue<T>`; the size stays out of the threads' signatures. Rejected: `BlockingQueue<T, N>` |
  | 3 | Full queue | `tryPush()` returns `false`; the new item is lost; nothing changes in the queue | Constant time; the alarm never waits for the SD card (§C.7); in a burst the first event is usually the cause. Rejected: blocking push with timeout (PI does not cover a wait on a condition variable); overwriting the oldest (loses the cause, leaves gaps in the log) **Amended by DEC-026** for the sensor and power threads |
  | 4 | Pop result | `std::optional<T>` | No stale item outside the `if`. Rejected: `bool` + output parameter; result enum |
  | 5 | Pop functions | `popUntil(Time)` and `tryPop()` only | Every function has a product user; absolute deadlines avoid drift. `popFor` moved to a test helper |
  | 6 | Clean stop | `close()`: wakes waiters, refuses pushes, lets the queue drain | The last `DISARMED` before a stop reaches `EVENT_LOG`, so the restored state is right. Rejected: no `close()` (up to 1 s per consumer, items forgotten); `close()` that discards |
  | 7 | Queries | `closed()`, `capacity()`, `highWater()`; no `size()`. **Amended by DEC-021 (5):** `rejected()` added; producers no longer log | Only answers that cannot go stale dangerously. `highWater()` measures the capacity margin |
  | 8 | Errors | Every pthread return code checked; `std::system_error`; failed unlock → syslog + `abort()` | Fail-loud, consistent with DEC-004 4.2 b; `ENOTSUP` (no PI in the C library) found at the first start |
  | 9 | File layout | One header: class first, definitions after | Template code must be visible where it is used |
  | 10 | Locking | Private RAII class `Lock` | Unlocks on every exit path, including exceptions |
  | 11 | Signal | `pthread_cond_signal` / `broadcast` with the mutex held | A low-priority producer (`CommThread`) preempted between unlock and signal would leave the consumer asleep; POSIX recommends it for predictable scheduling. Cost ≈ 5–10 µs of context switches in the worst case |
  | 12 | Time conversion | `toTimespec()` in `core/PosixTime.hpp` | One implementation for the queue and the periodic threads; `Time.hpp` stays free of OS headers |
  | 13 | Tests | 20 L1 tests; ThreadSanitizer; 20× repetition | PI and the condition-variable clock cannot be queried after creation: they are guaranteed by the constructor checks |

- **SOLID.** S: the queue only hands items over; the meaning of a lost item (history vs latest status) is handled by its producer. I: small interface (7 public functions). D: preserved; `logic` does not include the queue. No new interface types.
- **Consequences.** Producers must handle `false` (~~counter + syslog~~ **superseded by DEC-021: the queue counts, `main` logs**). `AlarmControllerThread` must resend the latest `PublishStatus` when it did not fit (**done, DEC-021 (4)**). Paho callbacks must catch exceptions (§M.1). Consumers must stop on "closed and empty". The prototype in `~/Embedded` must follow this contract when moved into the repository (DR-11).
- **Affected.** §E.2, §G.1, §J, §J.1 (DR-11), §K.4, §M.1; `pi/include/vigil/core/BlockingQueue.hpp`, `pi/include/vigil/core/PosixTime.hpp`, `pi/tests/test_blocking_queue.cpp`. No slide changes (slide 68 stays correct).
- **Sources.** Conversation of 23–28 Nov 2026 (decision-by-decision review; study notes in `~/Embedded/BlockingQueue_NOTES.md`, outside the repository).

#### DEC-019 — `AlarmLogic` contract (slice 1)

- **Problem.** §C.5 and §E.3 say what `AlarmLogic` owns, but not its interface: how events and timeouts enter, what it returns, when the status snapshot is published (including after a reboot), or who holds the "restore the warning after a beep" deadline. §E.2 placed that deadline in `AlarmLogic`, but the beep durations live in `outputs/Tones.hpp` and `AlarmOutputs` already tracks the end of each one-shot.
- **Current solution.** No `AlarmLogic` in the repository; `IntrusionFsm` (tested) expects `AlarmLogic` to evaluate the guards and the replies.
- **Decision (David, 28 Nov 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Scope | Slice 1 minimal: `IntrusionFsm` + the network state field; fire inactive and power on mains until their FSMs exist | Only code that can be tested now; each slice adds one member. Rejected: full skeleton with empty branches (untestable code, interfaces decided before the FSMs exist); no `AlarmLogic` (rules in the thread) |
  | 2a | Input | One entry point `handle(const Event&, Time now)`; on a queue timeout the controller passes `Event{}` (`EVT_TICK`). `now` is the processing time; `Event::timestamp` stays for latency measurement | Same shape as `IntrusionFsm`; expired deadlines are always applied before the event. Rejected: separate `onTimeout()` (deadline handling in two places); `step(std::optional<Event>, Time)` |
  | 2b | Output | `handle()` returns `AlarmActions { DesiredOutputs outputs; std::array<CommCommand, 8> comm; commCount }`; `AlarmLogic` owns an `OutputPolicy` and translates `Feedback` into beep/blink | The thread holds no rule; output scenarios are testable with `AlarmLogic` alone. Rejected: thread calls `OutputPolicy` (a rule in the thread); returning `OutputInputs` |
  | 3a | Status | Compare the current snapshot with the last one sent; publish only when different; the status is always the last command | Internal changes the app cannot see (exit and entry delay) publish nothing without special cases; later FSMs are covered automatically; keeps "log event → status". `operator==` added for `PublishStatus` and `RecordEvent` (`core/CommCommand.hpp`). Rejected: status per transition (spurious publish on a PIN in EXIT_DELAY, easy to forget); publish on any internal change (would publish EXIT_DELAY) |
  | 3b | Status after boot | `lastStatus_` starts empty, so the first `handle()` (at most 1 s after the controller starts) publishes the status | Replaces a stale retained status after a reboot (e.g. INTRUSION_ALARM restored as ARMED) with no extra code. Rejected: explicit `initialStatus()` call (extra step to remember); no boot publish (stale retained status) |
  | 4 | Deadlines | `AlarmLogic::nextDeadline()` = earliest FSM deadline, without the 1 s heartbeat limit. The beep-restore time is held by `AlarmOutputs`, exposed by a new `nextRestore()` query. The controller waits until `min(logic.nextDeadline(), outputs.nextRestore(), now + 1 s)` | One owner for tone durations; `logic` keeps depending on nothing; the warning returns right after the beep. Rejected: rely on the 1 s wake-up (warning or red LED silent for up to ≈ 1 s); restore deadline in `AlarmLogic` (`logic` ↔ `outputs` include cycle, the same end time stored twice) |
  | 5 | Remote replies | `Reply` postponed until `Protocol` exists (slice 6); `EVT_REMOTE_ARM` changes state and logs, with no reply yet | How `request_id` crosses the `Event` is a slice 6 design question. Rejected: numeric request reference now (decides `CommThread` design early); reply without correlation (useless to the app) |
  | 6 | Tests | 15 L1 tests for what `AlarmLogic` adds (boot status, status changes and order, outputs, deadlines, door-to-tone scenario); transitions stay covered by the `IntrusionFsm` tests | No duplicated tests; each test proves something only `AlarmLogic` does. Rejected: repeating every intrusion transition; a few long scenario tests (a failure does not name the rule) |

- **SOLID.** S: `AlarmLogic` decides, the controller only schedules, `AlarmOutputs` owns tone timing (choice 4 keeps duration knowledge in one place). D: preserved — choice 4 avoids a `logic` → `outputs` dependency. I: `AlarmOutputs` gains one const query. O: unchanged (rules stay `switch` statements, §F.3).
- **Consequences.** `AlarmOutputs::nextRestore()` and the controller wake-up rule are added in slice 2, with Ana's agreement (her class). When `Reply` arrives, `handle()` reads the intrusion state before calling the FSM (to tell `OK` from `ALREADY_ARMED`). Test helpers that build a state must discard the boot status.
- **Affected.** §C.5, §E.2, §E.4, §G.1, §G.2, §J, §K.4, §M.1, §M.2, §M.3, Appendix B; `pi/include/vigil/logic/AlarmLogic.hpp`, `pi/src/logic/AlarmLogic.cpp`, `pi/include/vigil/core/CommCommand.hpp`, `pi/tests/test_alarm_logic.cpp`, `pi/CMakeLists.txt`, `pi/tests/CMakeLists.txt`. Implementation Guide: no change now (its §6 is already marked superseded; Guide v2 takes this contract). No slide changes (the control-loop flowchart's "until the next deadline, at most 1 s" stays true).
- **Sources.** Conversation of 28 Nov 2026 (decision-by-decision review; study notes in `~/Embedded/AlarmLogic_NOTES.md`, outside the repository).

#### DEC-020 — Thread base classes: `WorkerThread`, `PeriodicThread`, `QueueThread<T>` (slice 2)

- **Problem.** §E.1, §E.3 and §F.4 fix the five threads (activation, priority, heartbeat timeout) and say that one abstract `WorkerThread` owns the life cycle and the error policy (Template Method). They do not say how one base serves both periodic and queue threads, what happens to a late periodic step, how SCHED_FIFO is requested without privilege, how exceptions, heartbeats, stop and destruction work, or what a queue thread implements. The 23 Nov draft outside the repository (DR-11) answered part of this against an older queue API.
- **Current solution.** No thread code in the repository. The draft `~/Embedded/WorkerThread.hpp` had one class where `period == 0` meant "`step()` waits by itself".
- **Decision (David, 2 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Structure | Three abstract classes: `WorkerThread` (life cycle, heartbeat, error policy, start/stop) and two bases derived from it, `PeriodicThread` (periodic sleep → `tick(now)`) and `QueueThread<T>` (queue wait → `onWake`). Both implement `step()` as `final`; every concrete thread derives from one of them | David leaned to this option. The two safety rules of a queue thread live in one place: the wait is bounded, so the heartbeat is never late; a closed and empty queue ends the thread, which otherwise would busy-loop at FIFO 80 with a fresh heartbeat the watchdog cannot detect. `period` and `overruns()` exist only where they mean something. Claude first recommended one class, assuming `QueueThread` would be empty, and revised the recommendation once it was clear that it owns the wait. Rejected: one class with `period == 0` (the two rules repeated in two subclasses, the mode only documented); each thread with its own loop (error policy repeated, contradicts DEC-004 4.2 b) |
  | 2 | Late periodic step | Keep the phase: skip the releases already passed and count them as overruns (`overruns()`) | No burst of back-to-back ticks at high priority when the system is already late; samples stay evenly spaced, so debouncing measures the right time; numbers for §K.3. Rejected: catch up in a burst; `next = now + period` (drift, phase lost) |
  | 3 | First tick | At once; `t0` is read inside the thread after `onStart()` | Debounce baselines and the three power samples start immediately; early heartbeat; a slow `onStart()` is not counted as an overrun. Rejected: first tick one period later; a common time grid (random delay of up to one period) |
  | 4 | No SCHED_FIFO privilege | `PTHREAD_EXPLICIT_SCHED` + SCHED_FIFO; on `EPERM` the thread is created as SCHED_OTHER, a warning goes to syslog and `realtime()` is false; any other error → `std::system_error`. The priority range is checked in the constructor | Never refuse to start (§E.7); the laptop tests run without root. Without `PTHREAD_EXPLICIT_SCHED` the policy would be inherited from `main` silently. Rejected: always fail (tests need root); a compile-time choice (build flag in `threads`, FIFO path untestable on the laptop) |
  | 5 | Unexpected exceptions | `run()` is `noexcept` and catches `std::exception` and `...`: syslog with the thread name, `failed()` becomes true, the thread ends (no more heartbeats → watchdog reset). `pthread_cancel` is never used | An exception crossing the `pthread_create` boundary terminates the whole process. With this choice the other threads keep working until the reset and the log names the failing thread. Rejected: let it escape; restart the thread or continue the loop (DEC-004); `abort()` at once (stops every thread, same reset time); a `FAULT(THREAD)` event (design change, kept as a suggestion in §M.3); error codes instead of exceptions (the queue and the standard library throw anyway). Slice 7: `HealthMonitor` also checks `failed()`, so the feeding stops at once |
  | 6 | Heartbeat | Monotonic time stored as `std::atomic<Clock::rep>` (lock-free, checked by `static_assert`), written by the base after every step, set in `start()`, `memory_order_relaxed` | `main` compares `now − last` with the timeout and keeps no state; `std::atomic<Time>` may hide a lock that a FIFO thread and `main` would share without priority inheritance; setting it in `start()` gives each thread one full timeout for `onStart()` and its first step. Rejected: a step counter; `beat()` called by the subclass; a mutex; a heartbeat queue |
  | 7 | Stop and destruction | `requestStop()` (flag), `join()`, `stop()` (both; idempotent). `join()` from the thread itself → `std::logic_error`. Concrete threads are `final` and call `stop()` in their own destructor; destroying a started, unjoined `WorkerThread` → syslog + `abort()` | Derived parts are destroyed first, so a join in the base destructor would be undefined behaviour; RAII stops the threads on every path, including an exception in `main`; the same rule as a joinable `std::thread`. Stop latency: at most one period or `maxWait`. Rejected: the owner always calls `stop()`; join in the base destructor; detach; composition (reopens choice 1) |
  | 8 | Configuration | Each concrete thread holds its own values (§E.1, §E.8) and passes `WorkerConfig { name, policy, priority, heartbeatTimeout }` plus `period`, or the queue and `maxWait`. The constructors check: name 1–15 characters; SCHED_OTHER → priority 0; SCHED_FIFO within `sched_get_priority_min/max`; timeout > 0; `0 < period < timeout`; `0 < maxWait < timeout` | **Chosen by David.** Claude recommended one table header passed by `main` (one place to compare with §E.1, short values in tests). Accepted consequence: tests of the concrete threads use the real periods and waits (a controller timeout test takes up to 1 s; the intrusion delays come from `IntrusionConfig` and stay short). Rejected: values in `vigil.conf` (not approved, §E.8) |
  | 9 | Queue-thread hooks | `wakeAt(now)` (default `Time::max()`, so only `maxWait` applies) and `onWake(std::optional<T> item, now)`, with `now` read after waking | One entry point with the shape of `AlarmLogic::handle` (DEC-019 2a): the controller passes `item.value_or(Event{})`; the work `CommThread` does on every wake-up (outbox, reconnection backoff) stays in one place. Rejected: `onItem` + `onTimeout`; a "timeout item" `T{}` (no meaningful empty `CommCommand`) |
  | 10 | Batching | One item per step; while items are queued, the next `popUntil` returns at once | `AlarmOutputs::apply()` plays a beep only when it receives it, so one `apply()` per batch would lose a key beep; every item gets its own heartbeat; no long steps. A transactional batch in `CommThread` is a slice-5 option, only if needed. Rejected: the base drains the queue in one step; a batch with one `apply()` |
  | 11 | `onStop()` | Virtual, empty by default; called once inside the thread when the loop ends normally (`requestStop()` or a closed and empty queue); never after a failure, including a failed `onStart()`; an exception in it follows the error policy. Only for cleanup local to the thread: `main` keeps the global stop order (§E.7) | **Requested by David himself**, for symmetry with `onStart()` ("always have the inverse"). Claude recommended leaving it out until a thread needed it (cleanup by `main` after `join()`, which gives a happens-before relation); David said he would accept it in slice 6 if it were proposed there, and chose to add it now |

- **SOLID.** S: the bases only schedule, wait and supervise; rules stay in `logic` and the global stop order in `main`. O: a new thread is a new subclass, with no change to the bases. L: every thread honours the same life cycle, heartbeat, error and stop contract (evidence for §F.2). I: each level receives only what it uses (`period` or `maxWait`); `main` sees only `lastHeartbeat()`, `heartbeatTimeout()`, `failed()` and `realtime()`. D: `QueueThread<T>` depends only on `BlockingQueue<T>`; `logic` includes nothing from `threads`. Cost: two more abstract types in `threads` (+2 boxes in the class diagram).
- **Consequences.** `LocalInputThread`, `SafetySensorsThread` (Ana) and `PowerMonitorThread` derive from `PeriodicThread`; `AlarmControllerThread` and `CommThread` derive from `QueueThread<T>`. The clean stop closes the queues, producers first, instead of relying on `requestStop()`, so every queued item is delivered. `HealthMonitor` checks `failed()` (slice 7). The slide 47 flowchart text and the class diagrams change (`DESIGN_DECK_CHANGES.md` v1.4). The `WorkerThread` of the 23 Nov draft is superseded (DR-11).
- **Affected.** §E.1, §E.3, §E.7, §F.4, §G.1, §G.2, §J, §J.1 (DR-11), §K.4, §M.1, §M.2, §M.3, §M.4, Appendix B; `pi/include/vigil/threads/WorkerThread.hpp`, `PeriodicThread.hpp`, `QueueThread.hpp`, `pi/src/threads/WorkerThread.cpp`, `PeriodicThread.cpp`, `pi/tests/test_worker_thread.cpp`, `test_periodic_thread.cpp`, `test_queue_thread.cpp`, `pi/CMakeLists.txt`, `pi/tests/CMakeLists.txt`; `docs/presentation/DESIGN_DECK_CHANGES.md` (new slides 38, 39, 47, 58). Implementation Guide: no change now (Guide v2 takes this contract).
- **Sources.** Conversation of 2 Dec 2026 (decision-by-decision review; study notes in `~/Embedded/WorkerThread_NOTES.md`, outside the repository).

#### DEC-021 — `AlarmControllerThread` (slice 2)

- **Problem.** §E.1, §E.2, DEC-019 (4) and DEC-020 fix the controller's base class, values, wake-up rule and hooks. They do not say how it receives `AlarmLogic` and `AlarmOutputs`, when the restored state is first shown, the order of outputs and commands, how a refused status is resent (DEC-018 consequence), how refusals are counted without blocking I/O in a SCHED_FIFO thread, who turns the outputs off at a clean stop, when FAULT(SPEAKER) is produced, or how the thread is tested. The 23 Nov draft (DR-11) was a template over `Logic`/`Outputs`, drained the queue in batches and called `syslog()` for every lost command.
- **Current solution.** No controller in the repository; the draft outside it (DR-11).
- **Decision (David, 8 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Dependencies | References to the concrete `AlarmLogic` and `AlarmOutputs`, owned by `main`; they belong to the thread from `start()` to `join()` | §E.3 composition root and §F.3 "concrete on purpose"; no new types; the tests use the real path from event to tone. Rejected: template `<Logic, Outputs>` (the draft's reason, classes not yet written, is gone); interfaces `IAlarmLogic`/`IAlarmOutputs` (+2 types, contradicts §F.3); thread owns them by value (constructor grows every slice; `main` could not use the outputs after `join()`) |
  | 2 | First wake-up | `onStart()` calls `process(Event{}, now)`: boot status and outputs of the restored state at once. `process()` is the only path from an event to its actions, shared with `onWake()` | At start-up no producer runs yet, so the first wait would always last the full 1 s, with the red LED off while ARMED. Rejected: do nothing (outputs wrong and status late for up to 1 s); first `wakeAt()` returns `now` (one-shot flag, hidden side effect in a query) |
  | 3 | Order | `outputs.apply()` first, then the CommQueue pushes | The speaker never waits for the queue mutex shared with `CommThread`; if a push throws, the local alarm already sounds until the watchdog reset (§C.7). Rejected: commands first (worst failure case: no local alarm). Not unit-testable; checked by reading the code |
  | 4 | Refused push | A refused `PublishStatus` is kept (`pendingStatus_`) and retried at the next wake-up (next event or ≤ 1 s), before the new commands; a newer status replaces it. A refused `RecordEvent` is lost | `AlarmLogic` assumes every status it returns was sent, so without a retry the retained status could stay stale for hours; the order "log event before the status that reflects it" is kept. Rejected: a buffer for refused records (contradicts DEC-018 (3); a second bounded queue); `AlarmLogic::statusNotDelivered()` (delivery knowledge in `logic`, breaks DEC-019 purity); a faster retry wake-up (more FIFO 80 wake-ups when the system is already overloaded) **DEC-026** lets the sensor and power threads retry their events |
  | 5 | Counting and logging refusals | The queue counts every refused push (`BlockingQueue::rejected()`, incremented under the mutex already held). Producers never log a refusal; `main` logs the growth of both counters once per episode in its 1 s loop (slice 7). **Amends DEC-018 (7)** | glibc 2.41 `syslog()` holds one global internal lock during formatting, `localtime_r` and a blocking `send()` to `/dev/log` (no `MSG_DONTWAIT`); the BusyBox 1.38 `syslogd` is a single SCHED_OTHER process. The time of one call is therefore unbounded **[ASSUMPTION: glibc internal locks have no priority inheritance]**. The rule applies to every producer (3 periodic threads, the controller, the Paho callbacks), so one counter per queue replaces one per producer. Chosen after David asked for a re-evaluation with research; it replaces Claude's first recommendation (log once per episode inside the thread). Rejected: `syslog()` per refusal (draft); a counter in each producer and `main` logs (5 counters); log once per episode in the thread (bounds the number of calls, not their time); own non-blocking logger (+1 type, still a syscall in the real-time path); an asynchronous logging library (new dependency; spdlog async uses `std::mutex` without priority inheritance); a FAULT to the app (the queue is full) **DEC-026:** the two sensor threads also count their own losses (`dropped()`) |
  | 6 | Outputs off at a clean stop | `main` calls `AlarmOutputs::allOff()` after joining the controller; the controller has no `onStop()` | Follows §E.7 and DEC-020 (11); also covers a controller that failed (`onStop()` never runs after a failure). Rejected: `onStop()` (misses the failure case, code duplicated in `main`); leave it to the kernel (`release()` behaviour not decided) **Amended by DEC-027 (6, 8):** `main` does it through the hardware interfaces |
  | 7 | FAULT(SPEAKER) | Postponed to slice 7, designed with the other FAULTs; place: `process()` after `apply()`, from `AlarmOutputs::pwmFailures()` | SPEAKER is the atypical FAULT (it originates inside the controller); `EventType`/`EventLogDetail` have no FAULT values yet; the real driver is not connected. Rejected: now through `AlarmLogic` (FAULT flow designed from its one atypical case); direct push of `RecordEvent{FAULT}` (a rule in the thread) **Done: DEC-027 (4)** |
  | 8 | Tests | 10 L1 tests with the real `AlarmLogic` and `AlarmOutputs` and local thread-safe fakes of `IPwm`/`IGpioOutput`; 2 `BlockingQueue` tests for `rejected()` | Each test proves something only the controller adds; no dependency on the simulated devices of `hw/sim`. Rejected: wait for `SimPwm`/`SimGpioOutput`; test `process()` synchronously (test-only API, `wakeAt` untested) |

- **SOLID.** S: the thread only schedules; rules stay in `logic`; the meaning of a refusal stays in its producer, and the queue only measures itself (like `highWater()`). O: future producers need no loss-handling code. L: honours the `QueueThread<T>` contract. I: `BlockingQueue` gains one query. D: `logic` still includes nothing from `threads` or `outputs`; hardware reaches the controller only through `AlarmOutputs` and the `hw` interfaces. Cost: one public query, no new types.
- **Consequences.** Producers no longer count or log refusals (the DEC-018 consequence "counter + syslog" is superseded). `main` logs `rejected()` of both queues (slice 7). `AlarmOutputs::allOff()` is needed (Ana, slice 7). Question to Ana: should the `release()` of the `vigil_pwm` character device stop both channels (safety net if the process is killed)? FAULT(SPEAKER) in slice 7. The draft controller of DR-11 is superseded. The controller tests take 1–2 s each (1 s `maxWait` and the stop latency).
- **Affected.** §0.3, §E.1, §E.2, §E.7, §G.1, §G.2 (DEC-018 (7) and consequences marked), §J, §J.1 (DR-11), §K.4, §M.1, §M.2, Appendix B, Appendix C; `pi/include/vigil/threads/AlarmControllerThread.hpp`, `pi/src/threads/AlarmControllerThread.cpp`, `pi/include/vigil/core/BlockingQueue.hpp`, `pi/tests/test_alarm_controller_thread.cpp`, `pi/tests/test_blocking_queue.cpp`, `pi/CMakeLists.txt`, `pi/tests/CMakeLists.txt`. No slide changes (the slide 47 text already shows `apply()` before the `CommCommand`s). Implementation Guide: no change now.
- **Sources.** Conversation of 8 Dec 2026 (decision-by-decision review; study notes in `~/Embedded/AlarmControllerThread_NOTES.md`, outside the repository); glibc 2.41 `misc/syslog.c`; BusyBox 1.38 `sysklogd/syslogd.c` and the Buildroot image (`/var/log` → `/tmp`, tmpfs); R. Bencina, "Real-time audio programming 101".

#### DEC-022 — `FireFsm` and the fire side of `AlarmLogic` (slice 3)

- **Problem.** §E.4 fixes the fire rules (NORMAL, FIRE_ALARM, SILENCED; 10 min silence; REACTIVATED / HAZARD_CLEARED; no FIRE_ALARM → NORMAL) and §E.3 lists `FireFsm`. They do not fix its contract, the smoke events, where "smoke present" is kept, how `AlarmLogic` gives fire priority, how the log details are represented, or what happens to the duplicate enums (N-15). Two defects were found while reviewing the code: `IntrusionFsm` accepted a remote disarm during a fire alarm, and smoke already present when the MQ-2 warm-up ends was taken as the baseline and never reported (a reboot during a fire would leave the house silent).
- **Current solution.** No `FireStatus` other than NORMAL; `AlarmLogic` passed `fireAlarmActive = false`; `DebouncedInput` took the first reading as the baseline for all four inputs (§E.7 step 6, DEC-004 4.1 b).
- **Decision (David, 9 Dec 2026, choice by choice)** — Status: approved; choice 2b also needs Ana's agreement **[OPEN]** (her class).

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Shape | Same contract as `IntrusionFsm`: `FireFsm(FireConfig)`, `onEvent(ev, now)` → `FsmActions` (expired deadline first, then the event), `state()`, `nextDeadline()`; always starts NORMAL | `AlarmLogic` treats both FSMs alike; the deadline rule stays inside the FSM. Rejected: one method per input (two styles; `AlarmLogic` would have to apply the deadline before each call); rules inside `AlarmLogic` (fallback B−, needs a new decision) |
  | 2a | Smoke events and state | `EVT_SMOKE_DETECTED` / `EVT_SMOKE_CLEARED` with `EventSource::MQ2`; `FireFsm` keeps `smokePresent_`, updated in **every** state, also where the change causes no transition | The guard belongs to the fire rules; without tracking in SILENCED a clear during the silence would be lost and the alarm would return without smoke. Rejected: one event with a new `Event` field; state in `AlarmLogic` passed as a guard (a rule in the coordinator); `FireFsm` reads `DebouncedInput` (forbidden, DEC-003a) |
  | 2b | Smoke at start-up | `DebouncedInputConfig::baselineInactive` (MQ-2 only): the baseline is "no smoke", so smoke present when the warm-up ends is reported after the normal 5-read confirmation. **Amends §E.7 step 6 and DEC-004 4.1 b for the MQ-2** | A reboot during a fire (watchdog, restart, HAT power cycle) must not leave the alarm silent; the 5-read confirmation still filters a noisy first reading; IR and button unchanged. Rejected: keep (fail-silent, contradicts §C.7); a one-shot check in `SafetySensorsThread` (rule in a thread, single-read baseline); restore the fire state from the database (contradicts DEC-004 4.1 b, does not cover a first boot with smoke) |
  | 3 | Fire first | `AlarmLogic::handle()` calls `FireFsm` first, then `IntrusionFsm` with `fireAlarmActive` read **after** the fire step; records fire → intrusion → status; feedback = first non-NONE | A fire that starts at the instant the exit delay ends blocks the arming. The keypad PIN silences the fire and disarms the intrusion side with no coordination code, because both FSMs receive the same event. Rejected: fire state from before the event (arms during a fire in that case); cross-FSM rules in `AlarmLogic` |
  | 4 | Remote disarm guard | `IntrusionFsm` refuses `EVT_PIN_CORRECT` from `REMOTE` while `fireAlarmActive`, like the other three fire guards; the keypad PIN keeps no fire guard on purpose | All fire guards in one place with one parameter. Rejected: a filter in `AlarmLogic`; postpone to slice 4 (a known defect from slice 3 on). Slice 4 must check the fire **before** the PIN, so no attempt is counted and no hash is computed during a fire (§E.4) |
  | 5 | Log details | `EventLogDetail` gains `DETECTED`, `REACTIVATED`, `FIRE`; `HAZARD_CLEARED` uses `NONE` | Smallest change; `Protocol` maps one enum to the §I.4 text. Mismatched pairs are caught by tests. Rejected: a variant per category, one struct per record type, text. The `LOW_BATTERY` voltage is decided in slice 5 |
  | 6 | N-15 duplicate enums | Keep both pairs; `AlarmLogic` translates with `toFireStatus()` (and `toPowerStatus()` in slice 5), as `toArmedStatus()` already does | Rule states and the app contract stay apart: a new internal state cannot reach the app by accident; no change to Ana's `OutputPolicy`. Rejected: merge both pairs; merge only the power pair |
  | 7 | Deadlines | `AlarmLogic::nextDeadline()` = earliest of the FSMs' own deadlines (`earliest()`, reused by slices 4–5) | Each deadline lives in one place. Rejected: a central list in `AlarmLogic` (the same time stored twice) |
  | 8 | Tests | 12 `FireFsm` tests (transitions), +2 `IntrusionFsm` (guard; keypad without guard), +8 `AlarmLogic` (combination only); 2 `DebouncedInput` tests with choice 2b | DEC-019 (6) criterion: each test proves what only that class does. Rejected: everything through `AlarmLogic`; `FireFsm` only |

- **SOLID.** S: fire rules in `FireFsm`; `AlarmLogic` only orders the calls and merges the results; turning signals into facts stays in `devices` (2b). O: `PowerFsm` joins the same sequence and `earliest()`; a new log detail is one enum value. D: `IntrusionFsm` receives a `bool`, never a `FireFsm`; `logic` still depends on nothing outside `core`. Cost: one new class (`FireFsm`, already in §E.3), one config field in `DebouncedInput`.
- **Consequences.** `AlarmLogic(IntrusionConfig, IntrusionState, FireConfig = {})` and a `fireState()` query. Until Ana adds `baselineInactive` and configures the MQ-2 in `SafetySensorsThread`, smoke present at start-up is still not reported. N-15 is closed. AT-10 also covers a boot with smoke present.
- **Affected.** §0.3, §C.5, §E.3, §E.4, §E.7, §G.1, §G.2 (DEC-004 4.1 b marked), §J, §K.2 (AT-10), §K.4, §M.1, §M.2, §N.1 (N-15), Appendix B, Appendix C; `pi/include/vigil/logic/FireFsm.hpp`, `pi/src/logic/FireFsm.cpp`, `pi/include/vigil/core/Event.hpp`, `pi/include/vigil/core/CommCommand.hpp`, `pi/include/vigil/logic/States.hpp`, `pi/src/logic/IntrusionFsm.cpp`, `pi/include/vigil/logic/AlarmLogic.hpp`, `pi/src/logic/AlarmLogic.cpp`, three test files, both `CMakeLists.txt`; `DebouncedInput` (Ana, pending). `DESIGN_DECK_CHANGES.md` v1.5 (slide 13, AT-10). Implementation Guide: no change now.
- **Sources.** Conversation of 9 Dec 2026 (decision-by-decision review, including an explanation of guards; study notes in `~/Embedded/FireFsm_NOTES.md`, outside the repository).

#### DEC-023 — PIN checking: `PinDigits`, `PinHasher`, `PinGuard` and the PIN side of `AlarmLogic` (slice 4)

- **Problem.** §E.4 fixes the PIN rules (one shared counter, 5 failures → 5 min lockout, no hash during a lockout, 4–6 digits, PBKDF2 text form, constant-time comparison, change_pin replies) and §E.3 places `PinGuard` and `PinHasher` in `logic`. Nothing said where a typed or remote PIN is checked, how it crosses the EventQueue, which library computes the hash, how a new PIN is stored without RAM and disk disagreeing, or how `AlarmLogic` receives the stored hash. `EVT_PIN_CORRECT` meant "already checked", but nothing checked it, and a producer pushing it would have disarmed with no PIN.
- **Current solution.** `EVT_PIN_CORRECT` sent by producers and passed to the FSMs; no hash, no counter, no lockout in the code.
- **Decision (David, 10 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Where the PIN is checked | The digits travel in the event; `AlarmLogic` checks them in the order fire → lockout → hash → counter | The only option that keeps the §E.4 order with no state shared outside the queues; the cost at FIFO 80 (≈ 20–50 ms per hash) is bounded by the lockout (at most 5 in a row) and stays within §B.4. Rejected: the producer checks (a 50 ms hash breaks the 15 ms keypad period, AT-23; lockout and fire state would have to be shared); the hash delegated to `CommThread` (secret over two queues; keypad disarm waits for a SCHED_OTHER thread); fewer iterations |
  | 1b | Digits in the event | `PinDigits` (`core`): at most 8 digits, fixed size; moving out wipes the source (so `BlockingQueue::takeLocked()` wipes the slot with no queue change); the destructor wipes with `explicit_bzero()` | The whole path of the secret is cleaned. Rejected: a plain array (copies stay in RAM); `std::string` (may allocate, wipe not guaranteed); an index to a PIN stored elsewhere (state shared outside the queues — a "handle lent out") |
  | 2 | Hash library | OpenSSL `PKCS5_PBKDF2_HMAC` (SHA-256, 20 000 iterations, 32 bytes), 16-byte salt from `getrandom()`, `CRYPTO_memcmp`; text form `pbkdf2_sha256$<it>$<32 hex>$<64 hex>`; OpenSSL used only in `PinHasher.cpp` | Keeps the §E.4 format, runs on the laptop (3.0.13) and the Pi (3.6.4), CPU-only with a bounded cost at FIFO 80. For a 4–6 digit PIN no KDF resists an offline attack (≤ 10⁶ candidates); the protection is the lockout (NIST SP 800-63B rate limiting) and root-only database access. Rejected after research: PBKDF2 with the OWASP 600 000 iterations (0.6–1.5 s at FIFO 80, breaks the ≤ 1 s alarm target); Argon2id and scrypt (≥ 19 MiB allocated per check at FIFO 80 under `mlockall`; Argon2 missing in the laptop's OpenSSL 3.0; format change); hand-written PBKDF2; `crypt()`/yescrypt; a pepper (no secure element on the Pi 4, so it would sit on the same SD card, and a lost pepper file would make every PIN invalid) |
  | 3 | `PinGuard` | Small class: `lockedOut()`, `onWrong(src)` (WRONG_PIN, and on the 5th also PIN_LOCKOUT, attempt before consequence), `onCorrect()`, `onTick()` (lockout over: counter 0, no record), `nextDeadline()`; `AlarmLogic` runs the sequence | Counter rules in `PinGuard`, crypto in `PinHasher`, order in `AlarmLogic`; the FSMs do not change. Rejected: `PinGuard` with `onEvent` and the hasher inside (fire guard, crypto and counter mixed); fields in `AlarmLogic` |
  | 4 | PIN events | Producers send `EVT_PIN_SUBMITTED` (keypad) and `EVT_REMOTE_DISARM` (app) with digits; `EVT_PIN_CORRECT` is internal, created only by `AlarmLogic`, and ignored from the queue. Remote disarm order: fire → already disarmed → lockout → hash (§E.4) | Event names say what they are; closes the "disarm without PIN" path. Rejected: one event with the source deciding (different rules behind an `if`); keeping `EVT_PIN_CORRECT` as a producer event |
  | 5 | change_pin | `EVT_CHANGE_PIN` (current + new digits). `AlarmLogic` hashes the new PIN, keeps it in `pendingHash_` and sends `SavePin{PinHash}`; `CommThread` answers `EVT_PIN_SAVED` / `EVT_PIN_SAVE_FAILED` and **keeps and retries that answer** until the EventQueue accepts it; a `SavePin` the CommQueue refuses is reported at once as `EVT_PIN_SAVE_FAILED` (nothing was written). `PinHash` is binary (52 bytes); the text form exists only on disk | RAM and disk always agree with no timeout; the new digits never leave the controller. Rejected after a second analysis: the first version (a lost answer left the PIN "pending" forever; a timeout would let RAM and disk disagree); the new hash computed in a later controller step (complexity for a near-impossible coincidence; plan B if N-8 shows > 50 ms); `CommThread` hashing the new PIN (hashes during a lockout, against §E.4; event grows for everyone); incremental PBKDF2 (plan B) |
  | 6 | Boot injection | `AlarmLogic(AlarmLogicConfig cfg, IntrusionState initial, PinHash pin)`; `AlarmLogicConfig { intrusion, fire, pinGuard }`; the hash has no default | A forgotten hash does not compile (an empty hash would lock everybody out). Rejected: appending parameters; a default empty hash; a setter after construction |
  | 7 | Tests | 4 `PinDigits`, 8 `PinHasher` (H1 against a value computed with Python `hashlib`), 7 `PinGuard`, 15 `AlarmLogic` (sequences only), 1 controller (refused `SavePin`) | DEC-019 (6) criterion; the crypto and the wiping are tested on their own |

- **Found while writing and testing (no decision changed).** `PinHasher` has only static functions; `parse()` refuses more than 1 000 000 iterations (a corrupt row must not block FIFO 80 for minutes); `Event` gained constructors (it is no longer an aggregate) so `Event{type, src, ts}` stays warning-free with the PIN fields; `handle()` applies an ended fire silence before checking a PIN, so a remote disarm at that instant sees the fire as it is now; `sendComm()` returns whether a `SavePin` was refused; a valid keypad PIN gives a key beep (§E.4 "key beep only").
- **SOLID.** S: digits in `PinDigits`, crypto in `PinHasher`, counter in `PinGuard`, order in `AlarmLogic`, storage in `CommThread`/`PinStore`. O: a new PIN event reuses the sequence; a new iteration count changes only the stored value. D: no `logic` header includes OpenSSL; `logic` still does no I/O. Cost: two `core` types, `Event` ≈ 16 → 40 bytes, one `CommCommand` alternative, one external library linked into `vigil_core`.
- **Consequences.** `CommThread` (slice 5) must keep and retry the save answer. The replies to the app (`OK`, `INVALID_PIN`, `LOCKED_OUT`, `ALREADY_DISARMED`, `REJECTED_FIRE_ACTIVE`, `INVALID_NEW_PIN`, `SAVE_FAILED`) come in slice 6. The default-PIN source (Implementation Guide proposal: `/etc/vigil/secrets/default_pin_hash` written by a `vigil-pinhash` tool) is decided in slices 5/7 (**decided by DEC-027 (7): fixed PIN, no file and no tool**). `LocalInputThread` (Ana) sends `EVT_PIN_SUBMITTED`.
- **Affected.** §C.5, §E.2, §E.3, §E.4, §E.7, §G.1, §G.2, §J, §K.4, §M.1, §M.2, §M.3, §N.1, §N.2, Appendix B, Appendix C; `pi/include/vigil/core/{PinDigits,PinHash,Event,CommCommand}.hpp`, `pi/src/core/PinDigits.cpp`, `pi/include/vigil/logic/{PinHasher,PinGuard,States,AlarmLogic}.hpp`, `pi/src/logic/{PinHasher,PinGuard,AlarmLogic,IntrusionFsm,FireFsm}.cpp`, `pi/include/vigil/threads/AlarmControllerThread.hpp`, `pi/src/threads/AlarmControllerThread.cpp`, five test files, both `CMakeLists.txt`. `DESIGN_DECK_CHANGES.md` v1.6 (slides 37, 39, 48). Implementation Guide: no change now.
- **Sources.** Conversation of 9–10 Dec 2026 (decision-by-decision review with two research rounds; class material in `~/Embedded/Aula/`; study notes in `~/Embedded/PIN_NOTES.md`); OWASP Password Storage Cheat Sheet; NIST SP 800-63B; OpenSSL documentation (`PKCS5_PBKDF2_HMAC`, `EVP_KDF-ARGON2`); RFC 8018.

#### DEC-024 — Storage: `Database`, `EventStore`, `PinStore` with SQLiteCpp (slice 5)

- **Problem.** §E.5 fixes the two tables, the database file and the PRAGMAs, and §E.3 lists `Database` (RAII connection), `EventStore` (events + outbox) and `PinStore`. Nothing said how the code talks to SQLite, who may use the connection, where the event time comes from (`RecordEvent` carries none and `Time` is monotonic), where the enum ↔ text conversion lives, how a runtime failure is kept from reaching `WorkerThread` (an escaping exception means a watchdog reset, against DEC-004 4.3), which operations the stores offer, or how failures are tested.
- **Current solution.** No storage code; the obsolete Implementation Guide §9 (`StorageThread`, backup, `PENDING_NOTIFICATION`, a PI mutex shared by three threads) is not used.
- **Decision (David, 15 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Scope of slice 5 | Storage only: `Database`, `EventStore`, `PinStore` (+ `formatIsoUtc`). `CommThread` moves to slice 6 with MQTT; the start-up database procedure stays in slice 7 | Smaller slice; slices 5 and 6 are expected to be done in time, so an unanswered `SavePin` until slice 6 is acceptable. Rejected: storage + `CommThread` without MQTT; the same + a start-up function tested now |
  | 2 | SQLite access | SQLiteCpp (Buildroot package `sqlitecpp` 3.3.3, built against the system SQLite; laptop `libsqlitecpp-dev` 3.3.1) | No wrapper code to write and test. Chosen by David after a first choice of an own RAII wrapper, weighing the configuration cost and the exceptions; the exceptions are contained by choice 6. Rejected: the C API directly in each class (repeated `finalize` on every error path); own RAII wrapper (`Database` + `Statement`, ≈ 80–120 lines); Kompex SQLite (bundles its own SQLite, unmaintained) |
  | 3 | Concurrency | `SQLITE_OPEN_FULLMUTEX`, no mutex of our own; contract: one owner at a time (`main` at start-up and shut-down, `CommThread` while running) | Only one thread ever uses the database (§C.7: no FIFO thread touches the disk). Serialized mode costs nothing measurable next to the `fsync` of `synchronous=FULL` and turns a misuse into wrong values instead of memory corruption. Neither mode makes the classes thread-safe: a sequence of calls (insert + last id, a reused statement) is never atomic. Rejected: our own PI mutex (dead code; no FIFO thread uses it); `NOMUTEX` (a misuse becomes undefined behaviour, with no gain) |
  | 4 | Event time | `EventStore::append()` reads `system_clock` itself: the stored time is the write time | No caller can pass a wrong time. The difference from the decision time is the CommQueue wait (normally well under the 1 s precision of the column; possibly seconds under load, not measured). Rejected: the time as a parameter (keeps the slice 6 options open, but a default `time_point{}` would store 1970); a preformatted string |
  | 5 | Enum ↔ text | Private functions in `EventStore.cpp`, `switch` with no `default` | Every event reaches the app from the database, so only storage converts (`Protocol` reads text). The compiler warns when an enumerator is added. Rejected: free functions in `core` (speculative) |
  | 6 | Runtime errors (requirement R-1: no exception leaves the storage while running) | Every public function of `EventStore` and `PinStore` (and `Database::quickCheck`) is `noexcept` and one **function-try-block**; a failure goes to syslog (never values) and is returned as `false` / `nullopt` / empty. Only the `Database` constructor throws, at start-up, where `main` decides | The whole body is inside the `try` by construction; one failure test per public function proves it. Rejected: callers catch (catch sites spread over slices 6–7); only the SQLiteCpp `try*` functions (prepare, `bind`, `getColumn` still throw); clang-tidy `bugprone-exception-escape` (it likely does not see exceptions from compiled library code; not installed) |
  | 7 | `EventStore` operations | `append(type, detail)`, `lastArmEvent()`, `pending(limit)`, `markSent(id)` | All the SQL of `EVENT_LOG` done and tested now; slice 6 only adds the network. Rejected: `append` + `lastArmEvent` only; extras (count, purge: the table grows by kilobytes per year) |
  | 8 | Prepared statements | Prepared inside each call | No member can be left half-used after a failure; constructors cannot fail; the prepare cost is negligible at a few events per hour. Rejected: prepared once in the constructor (throwing constructor, `reset()` on every error path); prepared on first use |
  | 9 | `PinStore` | Typed: `load() → optional<PinHash>`, `save(const PinHash&) → bool` (one upsert); uses `PinHasher::format` / `parse` | Only a valid `PinHash` goes in or out; the text form stays owned by `PinHasher`. Adds the dependency `storage → logic`, in the allowed direction. Rejected: a text API (conversion repeated by callers, any string storable); moving `format`/`parse` to `core` (refactors approved slice 4 code for an allowed dependency) |
  | 10 | Library isolation | `Database.hpp` forward-declares `SQLite::Database` and holds a `std::unique_ptr` to it; only `storage/*.cpp` include SQLiteCpp; linked `PRIVATE` | Same pattern as `PinHasher` with OpenSSL; changing the library touches the storage sources only. Rejected: `SQLite::Database` by value in the header (the library leaks into `main`, `CommThread` and every includer) |
  | 11 | Forcing failures in tests | Writes: `PRAGMA query_only=ON` (same "readonly database" error as a read-only disk, at execution time); reads: `DROP TABLE` | Deterministic, no files or permissions, works as root. Checked on 15 Dec with SQLite 3.45. Rejected: `DROP TABLE` for everything (fails at prepare only); `chmod 444` (must happen before opening; reads still succeed; ignored by root); a mock of SQLite (contradicts "in-memory SQLite is the test double") |

- **Spec additions approved with the spec.** `Database::quickCheck()` (for the start-up step "open + `quick_check`"); creating `/var/lib/vigil/` is not a storage task (`S99vigil` or `main`, slice 7).
- **Found while writing and testing (no decision changed).** `formatIsoUtc` uses `std::chrono::floor` because `to_time_t` may round up; `pending()` caps `limit` at `INT64_MAX` because a negative SQLite `LIMIT` means "no limit"; an invalid `EventLogType` value is bound as NULL and refused by `NOT NULL` (tested); `PinStore::load` parses the text in place (`getText`), with no extra copy of the hash.
- **SOLID.** S: `Database` owns the connection and the schema, `EventStore` the events and the outbox, `PinStore` the PIN row; `PinHasher` keeps the text format. I: `EventStore` (4 operations, one user each) and `PinStore` (2) stay separate. D: nothing above `storage` sees SQLiteCpp or its exception type; new dependency `storage → logic` (`PinHasher`, pure and stable). L: the stores have one uniform contract (never throw, report failure). Cost: one external library, one struct (`StoredEvent`), one free function (`formatIsoUtc`).
- **Consequences.** `CommThread` (slice 6): keeps and retries the PIN save answer (DEC-023); the PUBACK goes through the CommQueue (or `CommThread` waits on the delivery token) so `markSent()` never runs on a Paho thread; it may choose to pass the monotonic decision time for `append` (would change `RecordEvent` and the `AlarmLogic` tests). Until slice 6 a `change_pin` leaves `pendingHash_` pending (later ones answer BUSY); not visible without the app. `LOW_BATTERY` stores a voltage in `details`, which neither `RecordEvent` nor `append` can carry yet (N-18). The Buildroot image must be rebuilt with `BR2_PACKAGE_SQLITECPP=y` before the next cross-build. Before NTP the Pi has no wall-clock time (no RTC), so events at boot may carry wrong times (N-17).
- **Affected.** §E.3, §E.5, §E.7 (steps 5–6), §G.1, §G.2, §J, §K.4, §M.1, §M.2, §M.4, §N.1, §N.2, Appendix B, Appendix C; `pi/include/vigil/core/IsoTime.hpp`, `pi/src/core/IsoTime.cpp`, `pi/include/vigil/storage/{Database,EventStore,PinStore}.hpp`, `pi/src/storage/{Database,EventStore,PinStore}.cpp`, `pi/include/vigil/core/CommCommand.hpp` (comment), both `CMakeLists.txt`, four test files, `buildroot/configs/{vigil_rpi4_defconfig,vigil_fragment.config}`. `DESIGN_DECK_CHANGES.md` v1.7 (slides 20, 25, 37, 40). `CLAUDE.md` (local). Implementation Guide: no change (§9 stays superseded by §E.5).
- **Sources.** Conversation of 15 Dec 2026 (decision-by-decision review); Buildroot 2026.08 `package/sqlitecpp`, `package/kompexsqlite`, `package/sqlite`; SQLiteCpp 3.3.3 headers (GitHub) and 3.3.1 headers (laptop); SQLite experiments (chmod, `query_only`, `DROP TABLE`, a non-database file); study notes and the class sources in `~/Embedded/Aula15_12/`; commit `497970e` (16 Dec).

#### DEC-025 — MQTT on the Pi: `Protocol`, `OutboxPublisher`, `MqttLink`, `ReconnectBackoff`, `CommThread` and the replies of `AlarmLogic` (slice 6)

- **Problem.** §C.3, §E.3 and §I fix the topics, payloads, outbox rule and connection parameters, and DEC-019 (5), DEC-023 and DEC-024 left open how a remote command is answered, how `CommThread` learns of a PUBACK without `markSent()` running on a library thread, and how the RGB LED learns the network state. Nothing said how `request_id` crosses the EventQueue, how the library's notifications reach `CommThread`, which JSON library is used, how the reconnection works, what the transport interface offers, or how the planned stop makes the broker publish the Last Will.
- **Current solution.** No `net` code; the 5 Nov prototype (`staging/threads-class/`, DR-1) followed the superseded architecture (`get_events`, `home1` hard-coded, DISCONNECT 0x00).
- **Decision (David, 21 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Scope of slice 6 | `Protocol`, `IMessageTransport`, `OutboxPublisher`, `MqttLink`, `ReconnectBackoff`, `CommThread`, the replies and the network state in `AlarmLogic`, DR-9 and an L2 test against the local Mosquitto; **no `main`** (`MqttLink` receives a filled `MqttConfig`; reading `broker.conf`/`vigil.conf` stays in slice 7) | The risky part (library, TLS) is done early; the same boundary as DEC-024 (the stores done, start-up in `main`). Rejected: also reading the configuration files now (part of `main`'s step 1); L1 only, without network (risk moved later); "full system on the laptop" as §M.4 said (needs `main`, i.e. slice 7) |
  | 2 | `request_id` across the EventQueue | A number: `Event::requestRef` (`std::uint32_t`, 0 = no request) and a table `ref → request_id` in `CommThread` | Chosen by David. `logic` never sees protocol text; `Event` stays 40 bytes (the field fills existing padding). Claude recommended a fixed 31-character box in the `Event` (no table). Rejected: the box (64 or 31 characters); packing the approved `request_id` format into 64 bits; one command at a time; MQTT 5 Response Topic/Correlation Data (still has to cross the queues); `CommThread` answering by itself; `std::string` in `Event` (allocation at FIFO 80) |
  | 3 | Content of `Reply` | `Reply {requestRef, ReplyResult, minutesLeft}`; `ReplyResult` has the 8 protocol results plus the internal `SAVE_BUSY` (sent as `SAVE_FAILED`, detail `BUSY`); `Protocol` writes every text (`LOCKED_OUT` → minutes; `INVALID_NEW_PIN` → `"4-6 digits"`) | The documented protocol (G5, G13) does not change; `logic` writes no text. Rejected: dropping the `detail` texts the app does not use; no `detail`; a text `detail` built by `AlarmLogic` |
  | 4 | Network state to `AlarmLogic` | `EVT_NET_CONNECTED` / `EVT_NET_LOST`, pushed by `CommThread`, which compares "state now" with "state the controller accepted" and tries again at each wake-up (once per wake-up, never in a loop) | The RGB colour cannot stay wrong for hours after one refused push (same reasoning as the `SavePin` answer, DEC-023). `tryPush()` never blocks, `CommThread` is SCHED_OTHER and the queue mutex has priority inheritance, so the retries never hold up the FIFO threads. Rejected: no retry; one event with a field; pushes from the library's threads; deducing it in `AlarmLogic` |
  | 5 | Library notifications | **No callbacks.** `CommThread` asks the transport at every wake-up (`connected()`, `connectResult()`, `tryReceive()` from the library's own message queue, `result()` of the publish in flight); `maxWait` = 100 ms, so the CommQueue has one producer (the controller) | No notification can be lost and the payload (with a PIN) never enters the CommQueue; everything MQTT runs in one thread; fully L1-testable. Cost: ≤ 100 ms to notice a command, a PUBACK or a CONNACK (far below §B.4), ~10 wake-ups/s. Rejected: callbacks pushing to the CommQueue (payload too big for `CommCommand`; a refused notification is lost); callbacks as a "doorbell" (in Paho 1.3.2 the message callback runs **before** the message is queued, so the doorbell can ring early); waiting on each delivery token |
  | 6 | JSON library | nlohmann/json, used only in `Protocol.cpp`; the parser is `noexcept` with a function-try-block | The most readable API; the error pattern of DEC-024. Re-evaluated assuming any library could be installed. Rejected: Boost.JSON (no-throw API and the same version on both platforms, but Boost as a dependency); RapidJSON (no release since 2016); cJSON/json-c (manual memory); jsmn or hand-written (a parser of our own) |
  | 7 | Shape of `Protocol` | A class built with `home_id` (six topics built once); each builder returns `OutMessage {topic, payload, retained}`; `validHomeId()` for `main` | The whole §I.3 table (topic, retained, JSON) in one place; `MqttLink` only transports. Rejected: free functions + a `Topics` class (topic and retained chosen by `CommThread`); separate topic getters; `Protocol` publishing by itself |
  | 8 | Reading commands | A `pin`/`new_pin` that is not 1–8 digits becomes an **empty** `PinDigits` (always invalid, so the command is still answered); plus: all §I.6 checks in `Protocol`; payload > 512 bytes refused before parsing; `request_id` 1–64 bytes; `pin`/`new_pin` must be JSON strings; unknown fields ignored; the refusal reason is a static text (never the payload) that `CommThread` logs | Every well-formed command gets a reply (Guide test 14 expects `INVALID_NEW_PIN` for non-digits). Rejected: a wrong format makes the command malformed (no reply, the app wrongly shows "not executed"); a new "invalid" state in `PinDigits` |
  | 9 | Reconnection | Our own `ReconnectBackoff` (pure, time injected, seeded): bound 1 → 60 s, wait random in [bound/2, bound] (jitter), the bound returns to 1 s **only after a session of ≥ 60 s**, first attempt immediate; `CommThread` starts every attempt and logs the reason once per episode (and again when it changes) | Chosen after David asked for what is best for the project rather than the literal slide text. Jitter: homes do not all reconnect at the same instant after a broker outage (DEC-015). Stable-session reset: a broker that accepts and drops at once (two Pis with the same `home_id`) is not hit every second. The reason code of a failure is visible (bad password). Rejected: the plain backoff (reconnects every second in that case); Paho's automatic reconnection (resets after each success, retries checked only every 3 s, no failure reason without callbacks, L2-only); Paho + a persistent broker session (a command could run after the app gave up); a blocking connect |
  | 10 | `IMessageTransport` | 7 methods: `startConnect()`, `connectResult()`, `connected()`, `publish(msg, track)`, `result(id)`, `tryReceive()`, `close()`. An attempt is OK only after CONNACK **and** the SUBACK of the command topic; only tracked publishes (the outbox) keep a result, read once | "Connected" always means "commands can arrive"; a refused subscription shows as a failed attempt with its reason code (where the broker reports it, see N-19). Rejected: subscribe as a separate step; several interfaces (one implementation, one user); no interface (L2-only tests) |
  | 11 | `OutboxPublisher` | One event in flight; ≥ 200 ms between publishes; PUBACK OK (reason < 0x80, incl. 0x10) → `markSent`; 0x97 → same event after 1 s; any other refusal → after 60 s, logged once per episode; a library error → next slot; lost link → forget the event in flight, start again from `pending()` after the next connection; the database is read only after `notifyNewEvent()` or a connection | Order by `id` holds by construction (§I.5). Rejected: a window of several events (a refusal reorders the list); marking SENT at publish |
  | 12 | Planned stop (**amends DEC-012 12.1**) | `MqttLink::close()` and its destructor send DISCONNECT with reason **0x04** ("with Will message"), built with `disconnect_options::v5()`; plan B (retained `offline` + DISCONNECT 0x00) only if a broker ignores 0x04 | Found while specifying: destroying a connected Paho client sends DISCONNECT 0x00 (`MQTTAsync_closeOnly`), which makes the broker discard the Will, so the app would show "online" with the Pi off; "close without DISCONNECT" is not possible with Paho. Doing it in the destructor also covers an exception in `main`. Rejected: `_Exit` without destroying the client (fragile: any unwinding sends 0x00); plan B first (brings back removed code). This restores DEC-005b 5b.4 a |
  | 13 | Request table in `CommThread` | A fixed ring of 16 slots indexed by `ref % 16`, each holding `{ref, request_id}`; a reply is published only if the slot still holds its `ref`; a refused push frees the slot | Bounded memory and no clean-up code or timers; a stale reply can never take another command's `request_id`. Only loses a reply if 16 newer commands arrive before it. Rejected: a map with expiry times (timers, sweep and limit to write and test); a list with expiry; a map without clean-up (grows on every lost reply) |
  | 14 | What `CommThread` does when it cannot act now | Status: kept with **the time it was received** and republished after each connection; reply while offline: dropped; command refused by the EventQueue: dropped and logged, never retried; network state and `SavePin` answer: retried every wake-up; ≤ 8 received messages per wake-up; no `wakeAt()` of its own (everything at the 100 ms polling resolution) | A reconnection does not make the status look like a new change; a late disarm reported as "not executed" would mislead. Rejected for the status time: the time of each publish |
  | 15 | Tests | L1 for everything except `MqttLink` (fake transport + in-memory SQLite); an automatic L2 executable against the local Mosquitto (label `l2`, skipped without the `VIGIL_L2_*` variables, passwords read from files) | The slice's integration point is proven repeatably, including AT-15. Rejected: manual L2 scripts; a mock of Paho |

- **Found while writing and testing.**
  - Paho C uses the DISCONNECT reason code only when the options structure has `struct_version ≥ 1`; `disconnect_options()` builds version 0, so the reason code is ignored **without any error** and 0x00 is sent. This is the cause recorded in DR-3 (5 Nov prototype). Connect options built from the v3 defaults likewise lose the broker's CONNACK reason code. `MqttLink` therefore builds both as v5 (`connect_options(MQTTVERSION_5)`, `disconnect_options::v5()`), which exist only from Paho C++ 1.3.
  - Ubuntu 24.04 ships Paho C++ 1.2.0 / C 1.3.13; the image has C++ 1.3.2 / C 1.3.16. Decided by David the same day: the laptop builds the image's versions from the Buildroot source tarballs (`pi/tools/build-paho-host.sh`, into `~/.local/paho-1.3`, no `sudo`); `pi/CMakeLists.txt` requires `PahoMqttCpp 1.3`.
  - Mosquitto 2.0.18 grants a SUBSCRIBE its ACL forbids and then never delivers (the isolation holds, but the refusal is not visible as a failed attempt); EMQX is expected to answer 0x87 (not verified, N-19).
  - `MqttLink`: `get_subscribe_response()` returns a temporary; keeping a reference into it was a dangling reference (found by `-Wdangling-reference`, fixed).
  - Refinements of the approved spec, no decision changed: `result()` is not `const` (a completed result is read once, so the table of tokens cannot grow); the pushes to the EventQueue are the **last** step of a wake-up, so a connection or a loss is reported in the same wake-up; a failed `markSent()` waits 60 s before the event is sent again (otherwise a failing disk would resend it 5 times per second); the thread is named `vigil-comm`; `Protocol` also refuses a message that is not on the command topic; the 5th wrong remote PIN answers `INVALID_PIN` (with `PIN_LOCKOUT`), as approved.
  - `FireFsm` and `IntrusionFsm` list the two new event types among the ignored ones (no `default:`, `-Wswitch`); the `EVT_KEY_PRESSED  ,` spacing in `Event.hpp` was fixed (DR-19: style fixed when the file is next changed).
- **SOLID.** S: `Protocol` owns the whole message contract, `MqttLink` only transports, `OutboxPublisher` only the sending policy, `ReconnectBackoff` only when to retry, `CommThread` only schedules and correlates; `AlarmLogic` decides every reply. O: a new home is configuration (unchanged from DEC-015). L: `MqttLink` and the test transport honour the same contract (L1 and L2 tests). I: `IMessageTransport` has 7 methods, all used by its one client. D: `CommThread` and `OutboxPublisher` depend on `IMessageTransport`; only `MqttLink.cpp` includes Paho and only `Protocol.cpp` nlohmann; `logic` still depends only on `core`. Cost: one interface, four classes already listed in §E.3 plus `ReconnectBackoff`, and the value types `Reply`, `OutMessage`, `InMessage`, `ParsedCommand`, `MqttConfig`, `OpResult`.
- **Consequences.** `main` (slice 7): validates `home_id` with `Protocol::validHomeId()`, builds `MqttConfig` from `broker.conf` and the `Protocol`, seeds `ReconnectBackoff` (e.g. `getrandom()`), builds `OutboxPublisher` and `CommThread`, and closes the `MqttLink` after joining `CommThread` (its destructor does it too). The app must send `request_id`, `pin` and `new_pin` as JSON strings and a Message Expiry; a non-digit PIN is answered, not ignored. The laptop build needs Paho 1.3 (`pi/tools/build-paho-host.sh`); Ana must run it too. AT-15 still has to be run against EMQX (plan B if 0x04 is ignored). On Mosquitto an ACL error on the command topic is not reported as a connection failure.
- **Affected.** §0.3, §C.3, §C.4, §C.6, §E.1, §E.2, §E.3, §E.4, §E.7, §E.8, §F.4, §G.1, §G.2 (DEC-005b and DEC-012 marked, DEC-025 added), §I.1, §I.2, §I.5, §I.6, §J, §J.1 (DR-1, DR-3, DR-9), §K.1, §K.4, §M.1, §M.3, §M.4, §N.1 (N-1, N-19), §N.2, §N.5, Appendix B, Appendix C. Code: `pi/include/vigil/core/{Event,CommCommand}.hpp`, `pi/include/vigil/logic/AlarmLogic.hpp`, `pi/src/logic/{AlarmLogic,FireFsm,IntrusionFsm}.cpp`, `pi/include/vigil/net/*`, `pi/src/net/*`, `pi/include/vigil/threads/CommThread.hpp`, `pi/src/threads/CommThread.cpp`, both `CMakeLists.txt`, `pi/tools/build-paho-host.sh`, `pi/tests/{test_protocol,test_reconnect_backoff,test_outbox_publisher,test_comm_thread}.cpp`, `pi/tests/fakes/FakeTransport.hpp`, `pi/tests/l2/test_mqtt_l2.cpp`, `pi/tests/test_alarm_logic.cpp`. Broker (DR-9): `cloud/mosquitto/{acl,setup.sh}`, `cloud/test-broker.sh`, `cloud/emqx/{acl-rules.md,emqx.env.example}`, `cloud/README.md`, `buildroot/overlay/etc/vigil/broker.conf.example`. `DESIGN_DECK_CHANGES.md` v1.8; Implementation Guide validity box; `CLAUDE.md` (local).
- **Sources.** Conversation of 21 Dec 2026 (decision-by-decision review, 15 choices plus the Paho version choice); Paho C 1.3.16 and C++ 1.3.2 sources in the Buildroot build tree (`MQTTAsyncUtils.c` `nextOrClose`, `MQTTAsync_closeOnly`, `MQTTAsync_disconnect`; `async_client.cpp` `on_message_arrived`, `start_consuming`), Paho C++ 1.2.0 headers on the laptop and a probe of its `disconnect_options`; MQTT 5.0 §4.10 (request/response); "Exponential Backoff And Jitter" (AWS Architecture Blog); Mosquitto 2.0.18 broker log of the L2 runs.

#### DEC-026 — Retry of refused sensor and power events (DR-12)

- **Problem.** The sensors report only changes. If the EventQueue refuses `EVT_SMOKE_DETECTED`, the fire alarm stays silent until the smoke clears and comes back; a refused `EVT_CRITICAL_BATTERY` would miss the safe state. DEC-018 (3) and DEC-021 (4, 5) did not consider this case.
- **Current solution.** `SafetySensorsThread` and `PowerMonitorThread` (Ana, `a159454`, `6b4dff2`) already keep refused events and push them again, against those two decisions (DR-12).
- **Decision (David, 21 Dec 2026)** — Status: approved. The code stays as it is and the exception is recorded:
  - the two threads keep refused events in a small buffer (6 and 4 slots) and push them again at the next tick, oldest first; if the buffer is full, the new event is lost and counted by `dropped()`;
  - keys, button and PIN events are not retried (the user repeats the action), and neither is a refused remote command (DEC-025).
- **Rejected.** No buffers (a fire alarm can be missed); keeping only the latest state of each sensor (a "cleared" can erase a "detected" not sent yet); a shared buffer class now (one more type; reconsider if a third producer needs it).
- **SOLID.** S: each producer still decides what a refusal means, and now also owns its retry. O, L, I: no impact. D: `logic` unchanged.
- **Consequences.** Amends DEC-018 (3) and DEC-021 (4, 5) for these two producers only. `rejected()` counts refused **attempts**, not lost events; `main` logs it and `dropped()` separately. The L1 tests of the retry are missing (DR-19).
- **Affected.** §E.2, §G.1, §G.2 (DEC-018 and DEC-021 marked), §J.1 (DR-12), §M.2. No code change.
- **Sources.** Conversation of 21 Dec 2026.

#### DEC-027 — `main`: configuration, start-up, faults, supervision and clean stop (slice 7)

- **Problem.** §E.7 gives the order of the start-up and of the stop, but not the queue capacities, how the files are read, what replaces a component that cannot be opened, the path of a FAULT, the shape of the supervision, how the stop signal is received, or where the first PIN comes from (left open by DEC-023).
- **Current solution.** `main.cpp` was a placeholder.
- **Decision (David, 21 Dec 2026, choice by choice)** — Status: approved.

  | # | Topic | Choice | Main reason / rejected alternatives |
  |---|---|---|---|
  | 1 | Queue capacities | EventQueue 32, CommQueue 64 | One event gives at most 8 commands and the CommQueue waits for the SD card. An estimate, to be checked with `highWater()` on the Pi. Rejected: 16/16 (two worst-case events fill the CommQueue); 256/256 (hides a blocked consumer for longer) |
  | 2 | Configuration files | INI files read with the `inih` library. A bad value keeps only that default; `home_id` or `broker.conf` not usable means no MQTT, never no alarm. Times 1–3600 s. PIN attempts, lockout and thread values stay in the code | **Chosen by David.** Claude recommended a small parser of our own (one dependency less); `inih` avoids writing and testing one, and is a Buildroot package. Rejected: JSON (no comments, changes the approved format) |
  | 3 | Missing component | A neutral object with the same interface: `NullGpioInput`, `NullGpioOutput`, `NullPwm`, `NullPowerSensor`, `OfflineTransport`. RGB failure: syslog only | The other classes do not change. Rejected: "component absent" checks in every class; not starting the thread (one IR failure would also stop the other IR and the smoke sensor) |
  | 4 | FAULT path | `EVT_FAULT` with the component as `source`; `AlarmLogic` records each component once per boot. `main` queues the start-up faults before the threads start; the controller raises SPEAKER from `pwmFailures()`; `PowerMonitorThread` raises POWER_MONITOR after 3 failed reads in a row | "Once" is decided in one place. Rejected: each detector writes to the CommQueue (the rule repeated three times, more producers); a shared error class (already rejected by DEC-004) |
  | 5 | Supervision | `HealthMonitor` (pure, time injected) and `Watchdog` (magic close only in `disable()`). `failed()` stops the feeding for good; a late thread that recovers in time is fed again. No device: logged, the alarm runs without it | Testable on the laptop. Rejected: everything in `main`; an external watchdog program (sees the process, not a blocked thread) |
  | 6 | Clean stop | `sigtimedwait()` with a 1 s timeout is also the clock of the supervision. Order: producers → EventQueue → controller → outputs off → CommQueue → `CommThread` → MQTT → database → watchdog. `S99vigil` waits up to 10 s for the process to end | The watchdog is last, so a stop that hangs ends in a reset (**amends the order of §E.7**). Rejected: a signal handler (almost nothing is safe inside it); a signal thread (a sixth thread) |
  | 7 | First PIN and database | Fixed default PIN `1234` in `main.cpp`, hashed when stored; a warning at every start while it is in use. Corrupt database: kept aside, new one, default PIN, FAULT(DATABASE), disarmed. Database that cannot be opened or created: temporary one in memory, FAULT(DATABASE), the file is not touched | **Chosen by David** for simplicity. Claude recommended a root-only hash file made by a small tool, because this PIN is public in the repository. Rejected: a random PIN in the log (a PIN is never logged) |
  | 8 | Ana's classes | Not changed in this slice, at David's request | `main` turns the outputs off through `IPwm` and `IGpioOutput` instead of `AlarmOutputs::allOff()` (**amends DEC-021 (6)**). The POWER_MONITOR part of (4) waits for Ana (DR-15) |

- **Implementation notes (not separate decisions).**
  - `openStorage()` also moves the `-wal` and `-shm` files of a corrupt database, so old data is never applied to the new one.
  - `mlockall` only on the target; `SIGPIPE` ignored; `umask 077` (the database holds the PIN hash).
  - Until the hardware classes exist, `openHardware()` gives neutral devices: without faults in the simulation build, with one fault per component on the target.
- **SOLID.** S: reading, checking, supervising and wiring are separate units, and `main` has no alarm rule. O: a new component is one enum value plus one line in `openHardware()`. L: the neutral objects honour the interfaces (tested through the real classes). I: no interface changed. D: `AlarmLogic` and the threads still receive values and interfaces, never files or devices. Cost: 8 new types.
- **Consequences.** The laptop needs `libinih-dev` and the image `BR2_PACKAGE_INIH=y`. `IGpioInput::read()` cannot report a failure, so a line that fails after the start-up gives no FAULT (N-20). The default PIN must be changed from the app before the demonstration.
- **Affected.** See the change log (Appendix C). Code: new `core/{Config,HealthMonitor,Watchdog}`, `hw/NullDevices.hpp`, `net/OfflineTransport.hpp`, `storage/StorageStartup`, `main.cpp`; changed `Event.hpp`, `CommCommand.hpp`, `AlarmLogic`, `FireFsm.cpp`, `IntrusionFsm.cpp`, `AlarmControllerThread`, `EventStore.cpp`; `S99vigil`, `vigil.conf.example`, both Buildroot configurations.
- **Sources.** Conversation of 21 Dec 2026 (decision-by-decision review).

### G.3 Earlier decisions D-01…D-51 (Implementation Guide §17, 4 Nov 2026)

| ID | Topic | Status now |
|---|---|---|
| D-01 | Event-queue architecture, single decision maker | **Valid in principle**; structure replaced by DEC-003a/b |
| D-02 | One EventQueue + one CommandQueue per consumer; timers in the controller (epoll) | **Superseded** by DEC-003a |
| D-03 | Nine threads | **Superseded** by DEC-003a |
| D-04 | Abstract `WorkerThread`; SupervisorThread owns the watchdog | **Modified**: `WorkerThread` kept; supervision moved to `main` (DEC-003a, DEC-004) |
| D-05 | Priorities FIFO 80/70/50, OTHER | **Superseded** by DEC-003a |
| D-06 | Exactly one custom driver: PWM platform driver | **Valid**, modified by DEC-002 (sequence player) |
| D-07 | Own overlay; never `pwm-2chan` | Valid |
| D-08 | Driver failure → RGB + FAULT | **Modified**: FAULT(SPEAKER); RGB keeps showing power/network, no blink (DEC-001/004) |
| D-09 | libgpiod for GPIO, i2c-dev for INA219 | Valid |
| D-10 | Broker only, no backend | Valid |
| D-11 | EMQX Serverless chosen over HiveMQ Cloud, AWS IoT Core, self-hosted Mosquitto | Valid |
| D-12 | Outbox row for every alert before publishing | **Modified** by DEC-006 (every event; columns in `EVENT_LOG`) |
| D-13 | Log events not buffered; recovered with `get_events` | **Superseded** by DEC-006 / DEC-001 |
| D-14 | `get_events` returns the 20 newest | **Postponed** (DEC-001) |
| D-15 | Reconnection order: online → status → pending | Valid (pending events) |
| D-16 | App `client_id` and `request_id` format; foreign replies ignored | Valid (event-batch merge obsolete) |
| D-17 | Never stop reconnecting; auth errors every 5 min | **Modified** by DEC-006 (one backoff 1 → 60 s) |
| D-18 | Detection bounds: broker ≤ 60 s, Wi-Fi ≤ 2 s, Last Will ≈ 45 s | **Modified**: Wi-Fi ≤ 2 s removed (DEC-001) |
| D-19 | TLS per hop; broker sees `cmd` payloads (accepted) | Valid |
| D-20 | Users `vigil-device`/`vigil-app`, least-privilege ACL + deny-all, no login screen | **Modified** by DEC-015: per-home users `vigil-device-<home_id>` / `vigil-app-<home_id>`; least privilege, deny-all and no login screen kept |
| D-21 | `cmd` Message Expiry 30 s; Pi clean session | Valid |
| D-22 | Android foreground service holds the MQTT connection | Valid (DEC-006 6.4) |
| D-23 | Flutter, Android, one screen, app never validates | Valid |
| D-24 | Button → 60 s exit delay; remote arm immediate; both rejected during a fire alarm | Valid |
| D-25 | IR ignored when disarmed and in exit delay; 30 s entry delay | Valid (wording per DEC-010) |
| D-26 | Fire monitored 24/7, fail-loud | Valid |
| D-27 | Keypad PIN during fire → silence 10 min, DISARMED | Valid |
| D-28 | Silence timeout rules | Valid |
| D-29 | Priority fire > intrusion > fire silenced; one PIN silences both | Valid |
| D-30 | Remote disarm check order | Valid |
| D-31 | Remote arm check order, no PIN | Valid |
| D-32 | Shared wrong-PIN counter, 5 → 5 min lockout | Valid |
| D-33 | Low battery ≤ 30 % | **Superseded** by DEC-005a (≤ 6.7 V) |
| D-34 | ≤ 6.4 V → shutdown with power-off | **Superseded** by DEC-005b (safe state) |
| D-35 | One FAULT alert type, once per fault | Valid; component list per DEC-004 |
| D-36 | Database failure at boot: backup first, default PIN last | **Superseded** by DEC-001/004 (no backup) |
| D-37 | EVENT_LOG CHECK list, ISO 8601 text, `id` = `event_id` | Valid |
| D-38 | `PENDING_NOTIFICATION` with UNIQUE(event_id) | **Superseded** by DEC-006 (table removed) |
| D-39 | PIN_CONFIG single row, PBKDF2 string | Valid |
| D-40 | Topic tree `vigil/home1/…` | **Modified** by DEC-015: `vigil/<home_id>/…` (`home1` in the implementation and the slides) |
| D-41 | Fire silenced = alert; intrusion silenced = log event | **Modified** by DEC-014: only the fire version exists (alert); stopping an intrusion alarm logs only `DISARMED` |
| D-42 | Status fields incl. `battery_pct` | **Modified**: no `battery_pct` (DEC-001) |
| D-43 | `online` with timestamp; clean `offline` with reason; Last Will without timestamp | **Modified**: clean `offline` with reason removed (DEC-005b) |
| D-44 | Reply sets per command | **Modified**: `get_events` removed |
| D-45 | App card priority, 20-item list ordered by `event_id`, reconnection summary | **Modified**: arrival order, no summary, no battery % (DEC-006) |
| D-46 | Hardware review of 31 Oct ("PIR"/"Buzzer Module" labels, RGB at 5 V, divider, no RTC, INA219) | **Modified** by DEC-007 and DEC-010 |
| D-47 | FSMs and flowcharts both kept; FSM = `switch` | Valid (control loop per DEC-003a) |
| D-48 | Buildroot 2026.08, Bootlin stable toolchain, RPi kernel 6.12, libgpiod v1 | Valid |
| D-49 | C++17, CMake, Paho MQTT C++, nlohmann-json, SQLite, OpenSSL | Valid |
| D-50 | Local Mosquitto for development and tests | Valid |
| D-51 | NTP + saved date; start without waiting for NTP | Valid |

**Defaults from Guide §18.2 still in use:** G3 (keypad conventions), G5 (response `detail`), G7 (malformed/retained/non-expiring commands ignored without reply), G9 (door open at arming = limitation), G11 (no exit-delay tone), G12 (button outside DISARMED ignored + error beep), G13 (`SAVE_FAILED` `BUSY`). **Superseded:** G1, G2, G6, G8, G10, G14; G4 modified by DEC-005b.

**Revision Plan proposals (4 Nov) not adopted:** extra ≈ 35 test rows and a "Method" column (DEC-008); RGB fault blink latched (D11; removed by DEC-001); FaultComponent `UPS` (D13; became POWER_MONITOR in DEC-004); MQ-2 re-request every 10 s (D12; no retries, DEC-004); 9th keypad digit with error beep (D8; not decided, G3 default applies).

---

## H. Simplification history (8–9 Nov 2026)

Starting point: an 88-slide design with 9 threads, 4 queues, epoll + eventfd + 4 timerfds, a driver with 8 built-in patterns, a 3-table database, ≈ 12 features beyond the Analysis and ≈ 75 planned tests (≈ 110 proposed). Goal: a feasible, SOLID-compliant and defensible system, without losing any Analysis requirement.

| # | Original | Why it was excessive | Change | Type | Requirement still met | Decision |
|---|---|---|---|---|---|---|
| 1 | 9 threads | Threads created per responsibility, not per timing need | 5 threads + `main` | Merged | NFR-01 | DEC-003a |
| 2 | 4 queues (EventQueue + 3 CommandQueues) | One queue per consumer thread that no longer exists | EventQueue + CommQueue | Merged | — | DEC-003a |
| 3 | epoll + eventfd + 4 timerfds | Four timer objects for deadlines a pure class can hold | One condition-variable wait until the nearest deadline | Simplified | FR-04, FR-05 | DEC-003a |
| 4 | OutputThread | Driver `write()` returns at once; a thread added only latency | Outputs applied by the controller (`AlarmOutputs`) | Merged | FR-02, FR-08 | DEC-003a |
| 5 | StorageThread + NetworkMQTTThread | Cross-thread database reads and `IEventSink` callbacks | `CommThread` with `EventStore`, `OutboxPublisher`, `MqttLink`, `Protocol` | Merged (responsibilities kept as classes) | FR-11, FR-12 | DEC-003a/b |
| 6 | SupervisorThread restarting threads | Restart logic hard to test; LSP issues | `main` feeds the watchdog from heartbeats; reset + state restore | Simplified | NFR-02 | DEC-001, DEC-004 |
| 7 | IR edge-wait thread with 200 ms retrigger guard | Separate thread; libgpiod v1/v2 differences | Periodic sampling, 2-read confirmation | Merged / simplified | FR-01 | DEC-003a |
| 8 | Cross-thread `isSmokePresent()` | Shared state between threads | `SMOKE_DETECTED`/`SMOKE_CLEARED` events | Simplified | FR-05 | DEC-003a |
| 9 | Driver with 8 fixed patterns and base/one-shot rule | Policy in the kernel; rebuild to change a tone | Generic sequence player; policy in user space | Simplified | C-5, FR-02 | DEC-002 |
| 10 | `PENDING_NOTIFICATION` table for alerts only | Log events lost offline; extra table | `EVENT_LOG.status/sent_at` for every event | Merged and extended | FR-11, FR-12 | DEC-006 |
| 11 | `get_events` history sync | Extra command, extra Network→Storage dependency | — | Postponed, not presented | FR-11 met by the outbox | DEC-001 |
| 12 | Battery % in 10 % steps | Extra events and payload field | Voltage only in LOW_BATTERY | Postponed, not presented | FR-07 | DEC-001, DEC-005a/b |
| 13 | Power alerts at boot | Boot-time special cases | Initial power state decided silently | Postponed, not presented | FR-06 (runtime alerts kept) | DEC-001, DEC-005b |
| 14 | Database backup and restore | Extra recovery paths | New database + default PIN + FAULT | Postponed, not presented | NFR-02 | DEC-001, DEC-004 |
| 15 | App reconnection summary notification | Extra app logic | — | Postponed, not presented | FR-06 | DEC-001 |
| 16 | Wi-Fi loss ≤ 2 s by netlink (`LinkMonitor`) | Extra component; broker loss is what matters | Keep-alive detection ≤ 60 s | Removed | FR-09 | DEC-001 |
| 17 | RGB fault blink; FAULT retries every 10 s; RAM outbox | Extra states and timers | One FAULT per component per boot | Removed | NFR-02 | DEC-001, DEC-004 |
| 18 | Two reconnection rules (backoff + 5 min on auth errors) | Two code paths | One backoff 1 → 60 s | Simplified | FR-09 | DEC-006 |
| 19 | Power-off at ≤ 6.4 V with "offline + reason" and DISCONNECT 0x00 | Pi may stay halted when mains returns | Safe state; planned stop closes the connection without DISCONNECT (DEC-012) | Replaced | FR-07, NFR-02 | DEC-005b |
| 20 | Low battery at ≤ 30 % | Percentage no longer presented | ≤ 6.7 V | Represented differently | FR-07 | DEC-005a |
| 21 | ≈ 75 tests (≈ 110 proposed) in 3-column tables | Volume without method or traceability | Strategy + 24 acceptance tests; catalogue in the report (DEC-013) | Represented differently | All | DEC-008 |
| 22 | SOLID slide with claims per thread | False claims after the decisions | Evidence map + notes | Represented differently | C-3 | DEC-009 |
| 23 | 3-slide class diagram | Unreadable at slide size | Simplified diagram by package + full diagram on 2 detail slides (DEC-013) | Represented differently | C-7 | DEC-003b |
| 24 | App history sync, battery %, reconnection summary | Scope | One screen, last 20 events in arrival order | Simplified | FR-03, FR-06, FR-10 | DEC-006 |
| 25 | `ALARM_SILENCED (INTRUSION)` log event (review of 14 Nov) | Repeated `DISARMED`; misleading name; remote case ambiguous | Stopping an intrusion alarm logs only `DISARMED` | Removed | FR-12 | DEC-014 |

Effort and risk reduced: fewer threads and synchronisation points to verify, no kernel pattern logic, one database table less, no backup/restore paths, no netlink code, smaller app, and a smaller, traceable test set.

---

## I. Communication and data management

### I.1 Broker, accounts and ACL (D-10, D-11, D-20)

- **Production:** EMQX Serverless deployment `vigil-home1` (name kept; one deployment serves every home, DEC-015), MQTT 5 over TLS on port 8883, spend limit 0. **Tests:** local Mosquitto (`cloud/mosquitto/`) with the same users, ACL and port, using a test CA. Only the broker configuration file changes.
- **Users, per home (DEC-015, 15.4):** `vigil-device-<home_id>` (the Pi; password in `/etc/vigil/secrets/mqtt_pass`, mode 600) and `vigil-app-<home_id>` (all phones of that home). Implemented home: `vigil-device-home1`, `vigil-app-home1`. The local test broker also has `vigil-device-home2` / `vigil-app-home2`, used only for the isolation case of AT-16. The app must subscribe to its five topics one by one: EMQX refuses `vigil/<home_id>/#` with 0x87 (verified 21 Dec); Mosquitto accepts it, which hides the mistake.
- **ACL (12 rules per home + 1 deny-all; 13 rules for one home; `cloud/emqx/acl-rules.md`):** the device user of a home publishes `status`, `alert`, `event`, `response`, `connection` and subscribes `cmd`, only under `vigil/<home_id>/`; the app user of the same home publishes `cmd` and subscribes to the other five; **deny `#` for everyone as the last rule** (EMQX Serverless allows anything not matched). Credentials of one home give no access to another home's topics.
- **EMQX limits shaping the design:** 10 publishes/s per client (outbox paced at ≤ 5/s); 1000 queued messages per offline client; 10 subscriptions per client; free quota ≈ 13 % used.

### I.2 Connection parameters

| | Raspberry Pi | App (each phone) |
|---|---|---|
| `client_id` | `vigil-device-<home_id>` (derived from `vigil.conf`) | `vigil-app-XXXXXXXX` (8 random hex, generated once) |
| Username | `vigil-device-<home_id>` | `vigil-app-<home_id>` (from `broker.json`) |
| Clean Start / Session Expiry | 1 / 0 (no session kept: commands sent while the Pi is offline are discarded) | 0 / 7 days requested; the app uses the value granted in CONNACK (DEC-016) |
| Keep-alive | 30 s | 60 s |
| Last Will | `connection`: `{"state":"offline"}`, QoS 1, retained | none |
| Subscriptions (QoS 1) | `cmd`, after every CONNACK | `status`, `connection`, `alert`, `event`, `response`, after every CONNACK (DEC-016) |
| TLS | CA, certificate and host name verified; never falls back to plain MQTT | same |
| Reconnection | Never stops: exponential backoff up to 60 s with jitter, reset only after a stable session; logged once per episode (DEC-006 6.3 b, DEC-025) | app policy |

After every CONNACK and the SUBACK of `cmd` the Pi: publishes `{"state":"online","timestamp":…}` (retained) → full status (retained, with the time it changed) → pending events in `id` order (D-15, DEC-025).

### I.3 Topics

| Topic | Direction | QoS | Retained | Outbox | Content |
|---|---|---|---|---|---|
| `vigil/<home_id>/status` | Pi → app | 1 | yes | no (republished after each reconnection) | Current state |
| `vigil/<home_id>/connection` | Pi → app | 1 | yes | no | `online` or the Last Will |
| `vigil/<home_id>/alert` | Pi → app | 1 | no | yes | Alerts → phone notification |
| `vigil/<home_id>/event` | Pi → app | 1 | no | **yes** (DEC-006) | Log events (list only, no notification) |
| `vigil/<home_id>/response` | Pi → app | 1 | no | no | Command replies |
| `vigil/<home_id>/cmd` | app → Pi | 1 | never | — | Commands, Message Expiry 30 s |

`<home_id>` is the home identifier from `vigil.conf` (DEC-015); in the implementation and in the slides it is `home1` (15.6).

### I.4 Payloads (compact UTF-8 JSON; times ISO 8601 UTC)

```json
{"armed_state":"ARMED","fire_state":"NORMAL","power_source":"GRID","timestamp":"2026-11-03T15:00:00Z"}
{"state":"online","timestamp":"2026-11-03T15:00:05Z"}
{"state":"offline"}
{"event_id":57,"event_type":"FIRE_ALARM","timestamp":"2026-11-03T15:01:00Z","details":"DETECTED"}
{"request_id":"vigil-app-1a2b3c4d-18","type":"disarm","pin":"1234"}
{"request_id":"vigil-app-1a2b3c4d-18","result":"LOCKED_OUT","detail":"4"}
```

| Event type | Topic | `details` |
|---|---|---|
| `INTRUSION_ALARM` | alert | `IR1` / `IR2` |
| `FIRE_ALARM` | alert | `DETECTED` / `REACTIVATED` |
| `ALARM_SILENCED` | alert | `FIRE` |
| `HAZARD_CLEARED` | alert | null |
| `POWER_LOST` / `POWER_RESTORED` | alert | null (DEC-005b) |
| `LOW_BATTERY` | alert | voltage, e.g. `"6.68 V"` (DEC-005b) |
| `SHUTDOWN` | alert | null (DEC-012, 12.3) |
| `FAULT` | alert | `IR1` `IR2` `MQ2` `KEYPAD` `SPEAKER` `POWER_MONITOR` `DATABASE` (DEC-004) |
| `PIN_LOCKOUT` | alert | `LOCAL` / `REMOTE` |
| `ARMED`, `DISARMED`, `WRONG_PIN` | event | `LOCAL` / `REMOTE` |
| `PIN_CHANGED` | event | null |

Commands: `arm`, `disarm` (`pin`), `change_pin` (`pin`, `new_pin`); `get_events` no longer exists (DEC-001). Replies and their order: §E.4. `request_id` = `<client_id>-<counter>`. Not logged: key digits, button presses, the start of an entry delay, connectivity changes (syslog only). Never logged or published: any PIN, password or `cmd` payload.

### I.5 Delivery, ordering and offline operation

- **Outbox (DEC-006, 6.1 b'):** every event is inserted as `PENDING` before publishing; `OutboxPublisher` publishes pending events in `id` order at ≤ 5/s; PUBACK `0x00` or `0x10` → `SENT`; `0x97` (quota) → back off and retry; link lost before PUBACK → stays `PENDING`. Live and resent events always leave in `id` order. One event in flight at a time; 0x97 → the same event after 1 s; any other refusal → after 60 s, logged once per episode (DEC-025).
- **Remote command order:** response → log event → status. **New alert order:** stored → published → status.
- **Offline Pi:** local alarm, keypad and outputs unaffected; RGB shows the loss; events accumulate as `PENDING`. **Offline phone:** the broker keeps up to 1000 QoS 1 messages in the phone's session until the granted session expiry; after it, the queued messages are lost and the app starts a new session (DEC-016). Delivery is push: the broker sends each message to every session whose subscription matches, so every phone of the home receives it.
- **Duplicates:** QoS 1 can deliver twice; the app drops exact duplicates and lists events in arrival order (6.2 a), which is safe also after the database is recreated and `id` restarts.
- **Detection bounds:** broker loss on the Pi ≤ 60 s; the broker publishes the Last Will ≈ 45 s after the Pi goes silent; a planned stop publishes it at once because the Pi sends DISCONNECT with reason 0x04 (DEC-025, 12).

### I.6 Incoming command validation

Ignore retained `cmd` messages and messages without a Message Expiry property; require a JSON object with a string `request_id` (1–64 characters) and a known `type`; `disarm` needs `pin`, `change_pin` needs `pin` and `new_pin`; anything else → syslog, no reply (default G7). Also (DEC-025): payload ≤ 512 bytes; `request_id` 1–64 bytes; `pin`/`new_pin` must be JSON strings, and a value that is not 1–8 digits is taken as an empty PIN (always invalid), so the command is still answered (`INVALID_PIN` / `INVALID_NEW_PIN`); unknown fields are ignored; the log line names the reason only, never the payload.

### I.7 Android app (DEC-006, 6.4 a)

- Flutter, Android, one screen, light theme, no login; Material 3 tokens from the GUI document (green `#2E7D32`, grey `#5F6368`, amber `#B26A00`, red `#C62828`, primary `#1A4D8F`).
- **Status card** priority: fire > intrusion > fire silenced > armed/disarmed; power row "Mains"/"Battery" **without percentage**; online/offline from `connection` (Last Will; "Offline" without time).
- **Buttons** Arm, Disarm, Change PIN with dialogs, every Pi reply handled, 32 s timeout ("No response from the device. The command was not executed.").
- **List** of the last 20 events (alerts and log events), arrival order, exact duplicates dropped. Intrusion notification text: "Intrusion – door/window moved (IR1)" (DEC-010).
- **Notifications** only for the `alert` topic, through an Android foreground service (`specialUse` type) that keeps the MQTT connection open; permanent low-priority "VigilSystem – monitoring" notification.
- **One home (DEC-015, 15.5):** the app is configured for one home through `broker.json` (git-ignored: host, port, `home_id`, username `vigil-app-<home_id>`, password, optional CA); there is no home selection and no screen for it.
- **Out of scope:** history sync, reconnection summary, iOS, several homes or choosing a home, configuring delays from the app.
- **Risk:** the MQTT connection inside the foreground-service isolate is the hardest part; prototype it early.

### I.8 Security notes (D-19, D-20)

TLS protects each hop separately; the broker can read `cmd` payloads, including the PIN (accepted; `cmd` is never retained or stored). A leaked app credential can only send commands to its own home (disarm still needs the PIN, protected by the lockout); it cannot fake alerts, status or `online`, and it gives no access to another home (per-home users and ACL, DEC-015). A leaked device credential requires physical access to the SD card. The PIN hash uses PBKDF2-SHA256 with a random salt; the default PIN `1234` is public in the repository (DEC-027): change it from the app at installation. The current EMQX passwords are weak development ones: replace them before the demonstration. Change the Buildroot root password before the demonstration.

---

## J. Implementation status (evidence as of 21 Dec 2026)

| Subsystem | Status | Evidence |
|---|---|---|
| Repository skeleton | **Implemented** | `~/VigilSystem`, 2 commits on 4 Nov ("Add implementation guide and CLAUDE.md"; "Add project skeleton…"). Remote `origin` on GitHub configured **[VERIFIED 2 Dec: `git remote -v`]** |
| Local Mosquitto test broker + `cloud/test-broker.sh` (16 checks) | **Implemented, tested on the laptop** | Scripts and configuration in `cloud/`; users per home (`vigil-*-home1`, and `vigil-*-home2` for the isolation case of AT-16, DR-9); `test-broker.sh` 16/16 on 21 Dec (TLS, passwords, ACL, retained status, command expiry, Last Will, home isolation) **[VERIFIED 21 Dec]** |
| EMQX Serverless deployment and ACL | **Implemented, tested** | Deployment running; 2 users and 13 rules for `home1`; the old shared users and their rules deleted; `test-broker.sh` 13/13 (21 Dec). The isolation between homes is tested only on the local broker (EMQX has only `home1`) **[VERIFIED 21 Dec]** |
| Buildroot configuration and overlay | **Implemented** | `buildroot/configs/`, `buildroot/overlay/` (S40wifi, S99vigil, chrony). A build output folder exists in `~/buildroot/buildroot-2026.08/output/` **[UNVERIFIED: image content and boot on the Pi]**. `BR2_PACKAGE_SQLITECPP=y` added (`497970e`, 16 Dec, DEC-024); kernel fragment `vigil_kernel.fragment` (`CONFIG_PWM_BCM2835=y`) and init script `S30vigilpwm` (loads `/usr/lib/vigil/vigil_pwm.ko` before `S99vigil`) added by Ana (`93a52a4`, `4d96568`, 21 Dec). **The image has not been rebuilt since** (no `sqlitecpp` in the output folder, checked 21 Dec). Pending: BR2_EXTERNAL packages, `config.txt` (including `dtoverlay=` for the `vigil_pwm` overlay), `rt-tests`/`stress-ng`, choose Dropbear or OpenSSH; see DR-17, DR-18 |
| Pi application (`pi/`) — `core` (`Time`, `Event`, `CommCommand`, `BlockingQueue`, `PosixTime`), `IntrusionFsm` and `AlarmLogic` (slice 1, DEC-019) | **Implemented, tested (L1, laptop)** | 60/60 GoogleTest cases pass on the laptop (28 Nov): 20 `BlockingQueue`/`PosixTime`, 20 `IntrusionFsm`, 15 `AlarmLogic`, 5 core types. `BlockingQueue` tests also clean under ThreadSanitizer and with 20× repetition. Four `IntrusionFsm` bugs fixed on 28 Nov. Committed in `ff414a9` (28 Nov); earlier work in commits `ecdd043`…`922964f` |
| Pi application — `OutputPolicy`, `AlarmOutputs`, `Tones`, `DebouncedInput` | **Implemented (Ana), compiles; no own tests yet** | Added to `vigil_core` in `pi/CMakeLists.txt` on 28 Nov; the duplicate `OutputInputs` struct was removed from `States.hpp` (the one in `OutputPolicy.hpp` is used). `OutputPolicy` bug fixed on 28 Nov by David (the entry warning played in EXIT_DELAY instead of ENTRY_DELAY); `OutputPolicy` is now covered indirectly by the `AlarmLogic` tests. Ana to be informed. `AlarmOutputs::nextRestore()` implemented by Ana (`c8b615f`, 5 Dec); covered indirectly by the controller test `WakesAtOutputRestore`. `DebouncedInput::baselineInactive` (DEC-022 2b) implemented by Ana (`171d77e`, `08c8ea8`, 14 Dec), **no tests** (DR-19) |
| Pi application — `KeypadScanner`, `PinEntry` (slice 4), `IPowerSensor`, `PowerSupplyMonitor` (slice 5) | **Implemented (Ana), compiles; no own tests yet** | Commits `c8b615f`, `998582f`, `fd21194`, `aeb0768` (5–6 Dec); in `vigil_core` **[VERIFIED: builds on 8 Dec]**. `PinEntry` now keeps the digits in a fixed buffer wiped with `explicit_bzero` and hands them out as `PinDigits` (`5fe562a`, 14 Dec; the §M.3 suggestion). Empty placeholder files `hw/GpioLines`, `hw/Ina219`, `hw/PwmDevice` (`cd704e5`, 11 Dec), not in the build |
| Pi application — thread base classes `WorkerThread`, `PeriodicThread`, `QueueThread<T>` (slice 2, DEC-020) | **Implemented, tested (L1, laptop)** | 30 GoogleTest cases (2 Dec): 15 `WorkerThread` (one death test), 5 `PeriodicThread`, 10 `QueueThread<T>`; clean under ThreadSanitizer and with 20× repetition; cross-compiles for aarch64. Real SCHED_FIFO not tested (laptop, no root). Committed in `34de6a6` (6 Dec) |
| Pi application — `AlarmControllerThread` and `BlockingQueue::rejected()` (slice 2, DEC-021) | **Implemented, tested (L1, laptop)** | 10 controller + 2 queue GoogleTest cases (8 Dec); 102/102 pass; clean under ThreadSanitizer; the 12 new tests passed 20× in a row; cross-compiles for aarch64. Committed in `0e2d50e` (8 Dec) |
| Pi application — `FireFsm`, fire side of `AlarmLogic`, remote-disarm guard in `IntrusionFsm` (slice 3, DEC-022) | **Implemented, tested (L1, laptop)** | +22 GoogleTest cases (9 Dec): 12 `FireFsm`, 2 `IntrusionFsm`, 8 `AlarmLogic`; 124/124 pass; clean under ThreadSanitizer; `FireFsm`/`AlarmLogic`/`IntrusionFsm` 20× in a row; cross-compiles for aarch64. Committed in `5f17f80` (9 Dec). The MQ-2 part of DEC-022 (2b), `baselineInactive` in `DebouncedInput` (Ana): implemented on 14 Dec, no tests; the MQ-2 configuration (5 reads, warm-up, `baselineInactive`) is left to `main`, because `SafetySensorsThread` receives its `DebouncedInput` objects already configured |
| Pi application — `PinDigits`, `PinHash`, `PinHasher`, `PinGuard`, PIN side of `AlarmLogic`, refused `SavePin` in the controller (slice 4, DEC-023) | **Implemented, tested (L1, laptop)** | +35 GoogleTest cases (10 Dec); 159/159 pass; clean under ThreadSanitizer; 20× repetition; cross-compiles with OpenSSL 3.6.4. Committed in `abb2f90` (10 Dec). `LocalInputThread` (Ana): see the row below |
| Pi application — `SafetySensorsThread`, `LocalInputThread`, `PowerMonitorThread` (Ana) | **Implemented (Ana), compiles; no tests** | `SafetySensorsThread` (`a159454`, 14 Dec): IR1, IR2 and MQ-2, one event per confirmed edge. `LocalInputThread` (`5fe562a`, `3982197`, 14 Dec): button, keypad, `EVT_PIN_SUBMITTED` with `PinDigits`, and a new `EVT_KEY_PRESSED` for every confirmed key (answered with a key beep by `AlarmLogic`). `PowerMonitorThread` (`6b4dff2`, 15 Dec): `EVT_MAINS_LOST`, `EVT_MAINS_RESTORED`, `EVT_LOW_BATTERY`, `EVT_CRITICAL_BATTERY`; `Event` gained `millivolts` and `initial`. All three derive from `PeriodicThread` with the §E.1 values. The full suite (189/189) passes with them **[VERIFIED 21 Dec, copy of `origin/main`]**. Divergences and problems: DR-12…DR-16, DR-19 |
| Pi application — `Protocol`, `IMessageTransport`, `OutboxPublisher`, `MqttLink`, `ReconnectBackoff`, `CommThread`, replies and network state in `AlarmLogic` (slice 6, DEC-025) | **Implemented, tested (L1 + L2, laptop)** | +65 GoogleTest cases (21 Dec): 25 `Protocol`, 6 `ReconnectBackoff`, 9 `OutboxPublisher`, 13 `CommThread`, 12 `AlarmLogic`; 254/254 pass; 7/7 L2 tests against the local Mosquitto (TLS, CONNACK reason code, ACL isolation, command with expiry, PUBACK, DISCONNECT 0x04 → offline at once, command → reply end to end). Built against Paho 1.3 (`pi/tools/build-paho-host.sh`). **[Not committed]**. Cross-compile pending the Buildroot rebuild |
| Pi application — `main`, `Config`, `HealthMonitor`, `Watchdog`, neutral devices, `OfflineTransport`, `openStorage()`, FAULT path (slice 7, DEC-027) | **Implemented, tested (L1 + L2, laptop), only with neutral hardware** | +38 GoogleTest cases, 292/292 pass (21 Dec); the whole program: `pi/tests/l2/test-vigil.sh` 28/28 on the local Mosquitto and on EMQX. Not checked on the Pi: the watchdog, SCHED_FIFO, `S99vigil`, the image with `inih`. **[Not committed]** |
| Pi application — `formatIsoUtc`, `Database`, `EventStore`, `PinStore` (slice 5, DEC-024) | **Implemented, tested (L1, laptop)** | +30 GoogleTest cases (15 Dec): 3 `IsoTime`, 6 `Database`, 15 `EventStore`, 6 `PinStore`; 189/189 pass; the 30 new tests passed 20× in a row and are clean under AddressSanitizer + UBSan; no warnings. Committed in `497970e` (16 Dec). Cross-compile pending the Buildroot rebuild with `sqlitecpp` |
| Laptop prototype `staging/threads-class/` (5 Nov) | **Prototype of the superseded architecture; not committed; not integrated** | 69 unit tests passed and 8 demo checks on the laptop with simulated hardware and Mosquitto (5 Nov). Contains core queues, `WorkerThread`, `NetworkMQTTThread` + `MqttClient` (TLS, Last Will, backoff), `Protocol`, stub controller, `LocalInputThread`, `MQ2SensorThread`, `IRSensorsThread`, `PowerMonitorThread` with a fake INA219, simulated board. `GpioLines` (libgpiod v1) and `Ina219` written but **never compiled**. Its `net` code is superseded by slice 6 (DR-1) |
| `PowerFsm` and the power side of `AlarmLogic` (slice 5, Ana) | **Not started** | The power events of `PowerMonitorThread` reach `AlarmLogic` and are ignored; the status keeps `power_source` = GRID (DR-14) |
| `vigil_pwm` driver + overlay | **Implemented (Ana), compiles; not yet run on the Pi** | `a06b9f6` (16 Dec): character device `/dev/vigil_pwm`, sequence player (≤ 8 steps, repeat flag, 0 steps = stop LOW), UAPI in `driver/vigil_pwm_uapi.h` (frequency 20–20 000 Hz or 0, duty ≤ 100 % and ≤ 50 % on the speaker, duration 1–60 000 ms), one hrtimer + one work item per channel, a writer mutex, `release()` that keeps the outputs (fail-loud), `remove()` that sets both outputs LOW; manual test program `driver/test/pwmtest.cpp`; `make install` copies the module into the overlay (`93a52a4`, 21 Dec). Compiles against the Buildroot kernel tree with no warnings **[VERIFIED 21 Dec, in a copy]**; **[UNVERIFIED: not loaded on the Pi]**. Divergences: DR-16, DR-18 |
| Android app | **Not started** (`app/` empty) | A Figma Make prototype exists according to the GUI document **[UNVERIFIED: not in the repository]** |
| Hardware | **Not assembled, not validated** | Owned: Pi, red LED, RGB LED, speaker, 2 IR, breadboard, microSD. Rest ordered the week of 9 Nov |
| Design presentation | **88-slide deck (8 Nov) not yet updated** | Phase 4 decided (DEC-013); change plan v1.9 ready (`docs/presentation/DESIGN_DECK_CHANGES.md`, 71 slides); no slide edited yet |
| Documentation | **Consolidated** (9 Nov; updated 14, 18 and 28 Nov and 2, 8, 9, 10 and 21 Dec; v1.14 on 21 Dec) | Master Context v1.14, Guidelines v1.3, `CLAUDE.md` (local only since 18 Nov, DEC-017), `README.md`, hardware specification v2, Guide validity box and `docs/archive/` in the repository; mirror under `VigilSystem/` in the Claude Project; old Project documents removed. The Project instructions and the global working rules (`PASTE_IN_TEXTS.md`) were pasted by David (confirmed 14 Nov) |

### J.1 Discrepancies between code/documents and the approved design

| ID | Discrepancy | Action needed (future work, not done now) |
|---|---|---|
| DR-1 | The prototype follows the superseded architecture (separate IR/MQ-2/Network threads, epoll queues, 3 command queues, `get_events`, 5 min auth retry, `isSmokePresent()`, planned `LinkMonitor` and OutputThread) | Refactor into the DEC-003a/b structure; reuse `WorkerThread`, `PiMutex`, `MqttClient` (→ `MqttLink`), `Protocol`, backoff, keypad and debounce logic, INA219 and GPIO wrappers, simulated board. **Net part resolved 21 Dec (DEC-025):** `MqttClient` → `MqttLink`, `Protocol`, backoff rewritten; the thread and device parts were resolved by slices 2–5 |
| DR-2 | Prototype: keypad/button request failure → syslog only | DEC-004 requires FAULT(KEYPAD) **Path done 21 Dec (DEC-027):** the detection comes with `GpioLines` |
| DR-3 | Prototype planned stop: retained `offline` + DISCONNECT 0x00, because Paho did not pass reason 0x04 | ~~Replace by "close without DISCONNECT" (DEC-012, 12.1)~~ **Resolved 21 Dec (DEC-025, 12):** cause found (v3 disconnect options make Paho ignore the reason code); DISCONNECT 0x04 works with `disconnect_options::v5()` (L2 with Mosquitto) |
| DR-4 | Implementation Guide (two diverging copies) describes the superseded design | Validity box added on 9 Nov; Project copy archived; v2 in approved batches (DEC-011) |
| DR-5 | Project instructions, repo `CLAUDE.md` and `README.md` describe older designs | **Resolved:** `CLAUDE.md` and `README.md` replaced on 9 Nov; Project instructions pasted by David (confirmed 14 Nov) (DEC-011) |
| DR-6 | The Claude Project holds the 61-slide deck; the repo holds a 61-slide PDF (3 Nov); the current deck has 88 slides | David uploads the current deck to the Project and exports a new PDF to `docs/design/` |
| DR-7 | `staging/threads-class/README.md` says `BR2_PACKAGE_NLOHMANN_JSON` is missing, but `vigil_fragment.config` already has `BR2_PACKAGE_JSON_FOR_MODERN_CPP=y` (the Buildroot package name) | Probably no action; confirm at the first cross-build |
| DR-8 | Implementation Guide (§6.6, §10.4/§10.7 ordering, app texts table) still has `ALARM_SILENCED (INTRUSION)` | **Resolved 2026-11-14:** the references are marked as removed in the Guide (validity box note added); `DESIGN_DECK_CHANGES.md` v1.2 lists the slide actions |
| DR-9 | Repository configuration still uses the shared users `vigil-device` / `vigil-app` and only `home1` (DEC-015): `cloud/emqx/acl-rules.md`, `cloud/mosquitto/acl` and `passwd`, `cloud/README.md`, `cloud/emqx/emqx.env.example`, `cloud/test-broker.sh` (no cross-home check), `buildroot/overlay/etc/vigil/broker.conf.example` (`client_id` and `username` written in it), and the files in `secrets/` | Separate implementation batch: rename the users to `vigil-device-home1` / `vigil-app-home1`, add `home2` test users for the AT-16 isolation case, regenerate the Mosquitto `passwd` (needs the passwords in `secrets/`, done by David), update the EMQX console. Left unchanged on 14 Nov so the working test broker is not broken. **Resolved in the repository and the local broker 21 Dec (DEC-025):** users `vigil-*-home1` and `vigil-*-home2`, AT-16 isolation checks, examples without `client_id`/`username`. **Resolved 21 Dec**, EMQX console included (13/13) |
| DR-10 | Implementation Guide §10.1–§10.3, §11 and §13 describe one home with shared users | Validity box note added 2026-11-14 (DEC-015) |
| DR-11 | A first slice-2 draft written on 23 Nov outside the repository (`~/Embedded`: `WorkerThread`, `AlarmControllerThread`, `SafetySensorsThread` and their tests) uses an older queue API (`popFor`, `size()`, signal after unlocking) | Rewrite it in the repository against the DEC-018 contract, decision by decision, as was done for `BlockingQueue`. **Partly resolved 2 Dec:** `WorkerThread` rewritten as `WorkerThread` + `PeriodicThread` + `QueueThread<T>` (DEC-020); the draft `WorkerThread` is superseded. `AlarmControllerThread` rewritten on 8 Dec (DEC-021). **Resolved 14 Dec:** `SafetySensorsThread` rewritten by Ana on `PeriodicThread` (`a159454`); see DR-12 |
| DR-12 | `SafetySensorsThread` (`a159454`) and `PowerMonitorThread` (`6b4dff2`) keep refused events in a buffer of their own (6 and 4 slots), push them again at the next tick and count their own `dropped()`. This contradicts DEC-018 (3) (a refused item is lost) and DEC-021 (4, 5) (a buffer for refused records was rejected; producers do not count refusals), and every retry increments `BlockingQueue::rejected()` again, so `main` would log more refusals than there were. It addresses a **new** problem not covered by those decisions: a lost `EVT_SMOKE_DETECTED` edge leaves the fire alarm silent until the smoke clears and comes back (the same for the power edges) | **Resolved 21 Dec (DEC-026):** the buffers stay; the two decisions are amended |
| DR-13 | `EVT_KEY_PRESSED` (`5fe562a`) changes the `Event` and `AlarmLogic` contracts without a decision record; it answers N-16 (a key beep for every key, AT-23). In `AlarmLogic::checkPin` its `case` is written after `default:` (valid, but easy to misread) | Record the decision; move the `case` before `default:`. Left unchanged on 21 Dec |
| DR-14 | The four power events of `PowerMonitorThread` have no consumer: there is no `PowerFsm`, `AlarmLogic` passes them to the FSMs, which ignore them, and the status keeps `power_source` = GRID. Mains loss, low battery and the safe state are therefore not handled yet (§E.4 Power FSM) | `PowerFsm` and the power side of `AlarmLogic` (Ana, slice 5) |
| DR-15 | `PowerMonitorThread` skips an unreadable INA219 sample silently; DEC-004 (4.3) requires FAULT(POWER_MONITOR), and the comment of `IPowerSensor::read()` says the caller turns an empty reading into a fault | The path is ready (`EVT_FAULT`, DEC-027); the change in `PowerMonitorThread` (3 failed reads in a row) is Ana's |
| DR-16 | The driver changes steps through a work item: the hrtimer callback queues work on `system_highpri_wq`, which applies the step with `pwm_apply_might_sleep()`. §E.6 expected the step to be applied in the hrtimer callback with `pwm_apply_atomic()` (`pwm-bcm2835` is atomic). Every step after the first now also waits for a kworker (SCHED_OTHER) to run, which can delay the steps under load (AT-22, AT-23); the first step is applied in `write()` and is not affected. **[Not measured]** | Measure the step timing under load on the Pi (L3); decide whether to keep the work item or apply in the callback |
| DR-17 | `BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` holds an absolute path (`/home/david/VigilSystem/buildroot/configs/vigil_kernel.fragment`) in both `vigil_rpi4_defconfig` and `vigil_fragment.config` (`4d96568`): the image builds only from that checkout | Use a path relative to the configuration (for example through BR2_EXTERNAL) |
| DR-18 | The module reaches the image through a manual step: `make install` in `driver/` copies `vigil_pwm.ko` into the overlay, and `*.ko` is ignored by git, so a fresh checkout builds an image without the driver. No `config.txt` with `dtoverlay=` exists yet, so the overlay is not loaded and `/dev/vigil_pwm` would not appear even with the module in place | BR2_EXTERNAL kernel-module package (already pending in §M.1 Platform) and `config.txt` with the overlay |
| DR-19 | No L1 tests for Ana's classes: `DebouncedInput` (including `baselineInactive`, for which §M.1 asked for 2 tests), `KeypadScanner`, `PinEntry`, `PowerSupplyMonitor`, `SafetySensorsThread`, `LocalInputThread`, `PowerMonitorThread`. Guidelines §6: "every logic change comes with L1 tests; every hardware wrapper has a simulated implementation and passes the same contract tests". Smaller style deviations from Guidelines §6 in the same commits: `EVT_KEY_PRESSED  ,` in `Event.hpp`, the explanatory comments removed from the ignored-event `case` lists of `FireFsm` and `IntrusionFsm`, trailing spaces, files without a final newline | Tests by Ana (or as agreed); style fixed when the files are next changed |
| DR-20 | There is no simulated hardware (`hw/sim` is empty; slice 1, Ana) and no real hardware class (`GpioLines`, `PwmDevice` and `Ina219` are empty files; slice 6, Ana). `main` therefore runs with neutral devices, and on the Pi every component would be reported as a fault | Write them and connect them in `openHardware()` (`main.cpp`) |

---

## K. Testing and validation (DEC-008)

### K.1 Levels

| Level | Where | What |
|---|---|---|
| L1 — unit | Laptop, GoogleTest + ctest | `AlarmLogic` and FSMs with injected time; `DebouncedInput`, `KeypadScanner`, `PinEntry`, `PowerSupplyMonitor` on simulated hardware; `EventStore`/`PinStore` on in-memory SQLite; `Protocol`; `BlockingQueue` |
| L2 — integration | Laptop | `VIGIL_SIM` build + Mosquitto: `vigil_l2_tests` (label `l2`, DEC-025), `cloud/test-broker.sh`, `pi/tests/l2/test-vigil.sh` (the whole program, DEC-027), later the app |
| L3 — target | Raspberry Pi | Real hardware, `vigil_pwm`, power, real time under load, EMQX + app on a phone |

The same contract tests run on simulated (L1/L2) and real (L3) implementations of `IGpioInput`, `IPwm` and `IPowerSensor` (evidence for LSP). L1 and L2 can start now; L3 waits for the hardware.

### K.2 Acceptance tests (shown in the presentation; full English table in the deck change list)

| ID | Test | Level | Analysis requirements |
|---|---|---|---|
| AT-01 | Local arming with exit delay | L3 | Flexible Control; Entry/Exit Delay; Visual Status |
| AT-02 | Disarm during the entry delay | L3 | Entry/Exit Delay; Flexible Control |
| AT-03 | Intrusion alarm (phone alert ≤ 5 s) | L3 | Dual Detection; Distinct Alarms; Instant Alerts |
| AT-04 | Wrong PIN → lockout | L1 + L3 | Security; Flexible Control |
| AT-05 | Fire alarm in any state, distinct tone | L3 | Dual Detection; Distinct Alarms |
| AT-06 | Fire silence period and reactivation | L1 + L3 | Fire Alarm Silence Period |
| AT-07 | Remote arm/disarm; disarm rejected during fire | L2 + L3 | Flexible Control |
| AT-08 | PIN change from the app | L2 | PIN Management; Security |
| AT-09 | IR glitch rejected | L1 | Dual Detection |
| AT-10 | MQ-2 warm-up: no false alarm; smoke at boot is reported | L3 | Dual Detection |
| AT-11 | Mains failure and return | L3 | Power Resilience; Instant Alerts; Visual Status; Availability |
| AT-12 | Low battery, safe state and reboot | L3 | Power Resilience |
| AT-13 | Autonomy ≥ 3 h | L3 | Power Resilience |
| AT-14 | Offline events delivered in order | L2 + L3 | Pending Notification Handling; Connectivity Monitoring; Event Logging |
| AT-15 | Offline detection (Last Will and planned stop) | L2 + L3 | Instant Alerts |
| AT-16 | Secure channel (TLS, ACL, expired command; credentials of home A cannot publish or subscribe on home B's topics — DEC-015, case kept in the report catalogue, deck row unchanged) | L2 + L3 | Security |
| AT-17 | State restored after reboot | L2 + L3 | Availability |
| AT-18 | Watchdog recovery | L3 | Availability |
| AT-19 | Component fault | L2 | Availability |
| AT-20 | Corrupt database at boot | L2 + L3 | Event Logging; Availability |
| AT-21 | Custom PWM driver | L3 | Distinct Alarms; Visual Status |
| AT-22 | Alarm latency under load ≤ 1 s | L3 | Real-Time Responsiveness |
| AT-23 | Key → beep ≤ 100 ms; periodic loops without missed periods | L3 | Real-Time Responsiveness |
| AT-24 | 24 h stability | L3 | Availability |

Every Analysis requirement is covered by at least one acceptance test. The full catalogue (unit and integration tests) goes to the report (DEC-013, P4-2) and to the Implementation Guide v2.

### K.3 Real-time measurement method (note only; not in the presentation, DEC-008 8.3)

- Software: `CLOCK_MONOTONIC` timestamps at the reading that creates the event and at the driver `write()`; `cyclictest` for system latency; `stress-ng` for load.
- External: oscilloscope or logic analyser with one channel on the input pin (IR or MQ-2) and one on GPIO18; at least 50 samples; minimum, mean and maximum.
- **[OPEN]** Laboratory equipment availability is not confirmed; without it, software measurement only, with the limitation stated in the report.

### K.4 Results so far and limitations

- **No acceptance test has been completed.** The 69 unit tests and 8 demo checks of the superseded prototype (5 Nov) are not acceptance evidence.
- **After slice 7 (21 Dec).** **L1:** 292/292 (+38: `Config` 11, `StorageStartup` 9, `AlarmLogic` faults 4, `HealthMonitor` 4, `Watchdog` 3, neutral devices 5, `AlarmControllerThread` 1, `EventStore` 1). **L2, local Mosquitto:** 7/7 and the whole program 28/28. **L2, EMQX:** 6/6 (the two-home test is skipped) and 28/28. The L2 parts of AT-15, AT-17 and AT-20 are covered, but no acceptance test is complete: L3 is missing. ThreadSanitizer (L1, and a start and stop of the program) and AddressSanitizer + UBSan (L1 and the 28 checks) were clean; both ran with a temporary stand-in for inih, every other result with inih 55.
- **After slice 6 (21 Dec):** 254/254 GoogleTest cases pass on the laptop (`BlockingQueue`/`PosixTime` 22, `IntrusionFsm` 22, `AlarmLogic` 50, core types 5, `WorkerThread` 15, `PeriodicThread` 5, `QueueThread<T>` 10, `AlarmControllerThread` 11, `FireFsm` 12, `PinDigits` 4, `PinHasher` 8, `PinGuard` 7, `IsoTime` 3, `Database` 6, `EventStore` 15, `PinStore` 6, `Protocol` 25, `ReconnectBackoff` 6, `OutboxPublisher` 9, `CommThread` 13), also on a copy of `origin/main` with Ana's commits up to 21 Dec. **L2 (21 Dec):** 7/7 against the local Mosquitto, 3 runs; `test-broker.sh` 16/16. On 21 Dec the threaded tests were clean under ThreadSanitizer, the full suite under AddressSanitizer + UBSan, the new tests passed 20× in a row and the full suite 10× under `ctest -j16`; one test (`AtMostEightMessagesPerWakeUp`) was rewritten after it failed once under load (it read the queue in the middle of a wake-up). AT-15 passes with Mosquitto. On 15 Dec the 30 storage tests passed 20× in a row and under AddressSanitizer + UBSan; the full suite was not re-run under ThreadSanitizer (storage is single-threaded). Ana's classes and threads have no tests of their own (DR-19); the `vigil_pwm` driver compiles against the Buildroot kernel tree with no warnings (21 Dec) and has only a manual test program. The 90 earlier tests were run under ThreadSanitizer 5 times and 20× in a row (4 in parallel) on 2 Dec; on 8 and 9 Dec the full suite was clean under ThreadSanitizer (1 run each; on kernel 6.x the test binary must run under `setarch -R`), the 12 controller and queue tests passed 20× in a row on 8 Dec and the `FireFsm`/`AlarmLogic`/`IntrusionFsm` tests 20× on 9 Dec; on 10 Dec the full suite was clean under ThreadSanitizer and the PIN, `AlarmLogic` and FSM tests passed 20× in a row; the library cross-compiles for aarch64. The controller tests take 1–2 s each (1 s `maxWait` and the stop latency). The thread tests use wide timing tolerances; real SCHED_FIFO and the timing figures are L3. Nothing has run on the Pi yet. Not unit-testable by design (DEC-018): that the mutex really has priority inheritance and the condition variable really uses `CLOCK_MONOTONIC`.
- AT-19 is feasible only at L2 (a libgpiod read failure cannot easily be caused on the Pi).
- AT-18 needs a way to block one thread in a test build (for example a signal enabled only in that build).
- AT-12 doubles as the verification of the safe-state condition (HAT cuts and restores power).

---

## L. Presentation context

### L.1 Role

The Design presentation is the deliverable of the Design phase for SEA and STR, in English, assessed by the professor. It follows the Analysis presentation (deck A, 33 slides). It must reflect the approved architecture of this document, not the superseded one.

### L.2 What the professor expects

Explicitly attributed to the professor (G9 review, as recorded in the Revision Plan of 4 Nov):

| # | Expectation | How VigilSystem answers it |
|---|---|---|
| P1 | Physical deployment: breadboard, protoboard or PCB, and where each sensor is mounted | DEC-007 (7.3 b), slide 13 caption |
| P2 | Design patterns + SOLID map (pattern → class → problem) | DEC-009: slides 68 and 70 + notes |
| P3 | Class diagram following UML rules and a readable structure | DEC-003b: simplified diagram by package; full diagram on 2 detail slides by package (DEC-013) |
| P4 | Task slide with the role of each task | Thread table (DEC-003a) |
| P5 | One flowchart per task | Flowcharts for the 5 threads and `main` (deck change list) |
| P6 | Is SQLite a library or a server? | Library linked into the process (§E.5) |

Reported by David: SOLID is mandatory; no particular kind of driver is valued more than another; a different approach from previous years is expected.

### L.3 Lessons from other groups (context, not requirements)

- **G9 TrolTrack** (this year, well received): test tables with IDs (`TC-…`), an "Objective" column and an explicit test strategy line (host testing → Raspberry Pi integration → results). Adopted in DEC-008 in VigilSystem's own form.
- **G4 AllWaysSafe** (best last year): test cases and error handling organised per subsystem.
- The detailed slide-by-slide comparison made early in the 8 Nov conversation is only partly recoverable (§N.4).
- **Originality:** other groups' solutions are not requirements. The text of current slide 6 was reused from G4 and must be rewritten.

### L.4 Deck versions

| Version | Where | Use |
|---|---|---|
| 88 slides, 8 Nov 2026 | Team's working copy; uploaded to the conversation of 8 Nov | **Current baseline** for every slide number in this document |
| 61 slides, 2 Nov | Claude Project (`G8_VigilSystem_D_Presentation.pptx`) | Outdated — to be replaced by David |
| 61 slides, 3 Nov | Repo `docs/design/G8_VigilSystem_D_Presentation.pdf` | Outdated |
| 71 slides (target) | `docs/presentation/DESIGN_DECK_CHANGES.md` v1.9 | Result of DEC-013; not yet produced |

### L.5 What goes where (DEC-013)

- **Main presentation:** decisions and behaviour; concurrency view (5 threads + 2 queues); simplified class diagram by package; one flowchart per thread; FSMs; driver architecture and flowcharts; test strategy + 24 acceptance tests; SOLID notes, SOLID map and patterns; one end-to-end walkthrough slide; the full class diagram (overview + 2 detail slides by package). 71 slides, no annex.
- **Report, not the deck:** the full test catalogue (DEC-013, P4-2). The interface and message tables stay in the deck (condensed per P4-3; all 17 data and communication slides kept, P4-4).
- **Never presented:** battery %, `battery_pct`; power alerts at boot; database backup/restore; `get_events`/history sync; reconnection summary ("N alerts received"); Wi-Fi loss ≤ 2 s; thread restarts by a supervisor; RGB fault blink; power-off on critical battery; measurement equipment or "tests in the laboratory" (DEC-008, 8.3); where SOLID is not applied and the claim "new event = EventType value" (DEC-009); summaries or justification lines about differences from the Analysis (DEC-013, P4-6).
- **Readiness for several homes (DEC-015, 15.6):** not changed in the slides — topics and examples keep `home1`, and the AT-16 row keeps its current text. New documents, diagrams and code use `<home_id>`.
- **Change list:** `docs/presentation/DESIGN_DECK_CHANGES.md` v1.9 (English): new order (71 slides), the action for each of the 88 old slides, ready-to-paste text for new and merged slides, diagram list D1–D30 and the final checklist. It replaces the earlier Portuguese change list (archived).
- **How the deck is edited (DEC-013, P4-8/P4-9):** Claude edits text and tables only in batches David authorizes, and only on the slides named in each batch; Claude drafts the diagrams in draw.io and the team reviews them; the team does layout and images. The Gantt slide is not updated.

---

## M. Pending work

### M.1 Approved work

| Area | Task | Depends on |
|---|---|---|
| Documentation (DEC-011) | Consolidation done on 9 Nov. Project instructions and global working rules (`PASTE_IN_TEXTS.md`) pasted — **done** (confirmed by David, 14 Nov) | David |
| Documentation | Implementation Guide v2, in approved batches | This document |
| Presentation | Execute `DESIGN_DECK_CHANGES.md` (71 slides) in batches; Claude drafts diagrams D1–D30 in draw.io | David's authorization of each batch (DEC-013, P4-9) |
| Presentation | Upload the 88-slide deck to the Project; export a new PDF to `docs/design/` | David |
| Hardware | Order the parts (week of 9 Nov); measure the IR output now; on arrival test the HAT first (`0x42`, current sign, cut/restore at discharge); breadboard bring-up; protoboard; enclosure | Purchases |
| Software | `CommThread` may batch SQLite writes in one transaction if needed (DEC-020); 2 tests of `baselineInactive` (Ana, DR-19); the hardware classes, real and simulated, connected in `openHardware()` (Ana, DR-20); POWER_MONITOR fault in `PowerMonitorThread` (Ana, DR-15). Slice 7 closed the rest of this list on 21 Dec (DEC-027) | Ana |
| Software | `PowerFsm` and the power side of `AlarmLogic` with L1 tests (slice 5, Ana; DR-14) | — |
| Driver | Overlay, `probe()`, character device and sequence player written (Ana, `a06b9f6`); next: load it on the Pi, run `pwmtest`, measure the step timing under load (DR-16). The DEC-021 question on `release()` is answered by the code: it keeps the outputs (fail-loud, as §E.6) | Pi + speaker (owned) |
| Platform | BR2_EXTERNAL packages (including the `vigil_pwm` kernel module, DR-18), `config.txt` (with `dtoverlay=` for `vigil_pwm`), a relative path for the kernel fragment (DR-17), rebuild the image with `BR2_PACKAGE_SQLITECPP=y` (DEC-024) and `BR2_PACKAGE_INIH=y` (DEC-027; the laptops need `libinih-dev`), the laptop builds Paho 1.3 with `pi/tools/build-paho-host.sh` (Ana too, DEC-025), `rt-tests`/`stress-ng`, one SSH server, root password | — |
| Cloud | Repository and EMQX **done** (DR-9, 21 Dec); left: the EMQX limits (N-13) and strong passwords before the demonstration | David |
| App | Foreground-service + MQTT prototype early; then the one-screen app | Protocol in Guide v2 |
| Tests | L1/L2 now; L3 after hardware; 24 acceptance tests | — |

### M.2 Decisions and approvals still needed

1. Authorization of each deck-editing batch and each diagram draft (DEC-013, P4-8/P4-9).
2. Implementation roadmap update (Guide §19 is obsolete). The Gantt slide stays as it is (DEC-013).
3. Ana's agreement on the `OutputPolicy` fix from DEC-019 (entry warning in ENTRY_DELAY, already applied) is still not recorded. The other change, the `AlarmOutputs::nextRestore()` query, was implemented by Ana herself (`c8b615f`, 5 Dec).
4. Inform Ana of DEC-020: her `SafetySensorsThread` (and later `LocalInputThread` and `PowerMonitorThread`) derives from `PeriodicThread` and writes only `tick(now)`; the `WorkerThread` of the 23 Nov draft is superseded.
5. Inform Ana of DEC-021: her producer threads do not count or log refused pushes (the queue counts them, `main` logs them); `AlarmOutputs::allOff()` is requested for slice 7; question on the driver's `release()` stopping both channels.
6. Ana's agreement on DEC-022 (2b), `baselineInactive` in her `DebouncedInput` (implemented by Ana on 14 Dec); inform her that N-15 is closed with no change to `OutputPolicy`.
7. ~~Ana: `LocalInputThread` sends `EVT_PIN_SUBMITTED` with the digits in `event.pin` (DEC-023).~~ Done by Ana (`5fe562a`, 14 Dec).
8. Ana: how `LOW_BATTERY` carries its voltage to `EVENT_LOG.details` (N-18; DEC-024).
9. David, with Ana (left for later on 21 Dec, no code changed): DR-13 (record `EVT_KEY_PRESSED`), DR-16 (driver steps through a work item), DR-17 and DR-18 (Buildroot path and module packaging), DR-19 (tests for Ana's classes and style).
10. Inform Ana of DEC-026 and DEC-027:
    - her retry buffers stay (DEC-026); the L1 tests of the retry are missing;
    - `PowerMonitorThread` (DR-15): after 3 failed reads in a row, `enqueue(Event{EventType::EVT_FAULT, EventSource::POWER_MONITOR, now})`; the counter returns to 0 after a good read;
    - `AlarmOutputs::allOff()` is no longer needed: `main` turns the outputs off;
    - simulated hardware (`hw/sim`) and `GpioLines`, `PwmDevice`, `Ina219`: connected in `openHardware()` in `main.cpp` (DR-20); together: how `read()` reports a failure (N-20);
    - her laptop needs `sudo apt install libinih-dev`.

### M.3 Suggestions (not approved)

- Add a private git remote (backup, and access for Ana). **Partly done:** a remote `origin` on GitHub exists (seen 2 Dec); whether it is private and whether Ana has access is **[UNVERIFIED]**.
- Ask Ana to review DEC-001…DEC-013 and this document.
- Re-plan the implementation milestones against the Gantt (implementation until ≈ 27 Dec 2026, verification ≈ 1–15 Jan 2027).
- Add `-Werror=unused-value -Werror=implicit-fallthrough` to the compile options: these two warnings pointed at two of the four `IntrusionFsm` bugs fixed on 28 Nov.
- For slice 6: carry a command's `request_id` through the EventQueue as a small numeric reference (`std::uint32_t requestRef`), with `CommThread` keeping the table reference → `request_id`, so `Event` stays small and allocation-free (raised during DEC-019, choice 5). **Decided by DEC-025 (2).**
- A `FAULT(THREAD)` event, so the app learns that a thread failed before the watchdog reset (raised during DEC-020, choice 5, option E; it would add an event type and a dependency of the thread bases on the EventQueue, and does not work when the controller itself fails; not decided).
- ~~`PinEntry` fills a `PinDigits` instead of returning a `std::string`, so the typed PIN is wiped (raised during DEC-023; Ana's class; not decided).~~ Done by Ana (`5fe562a`, 14 Dec).

### M.4 Work split by slice (18 Nov 2026)

The implementation is built in vertical slices. Each slice ends at an integration point that both members test together. Recorded by David on 18 Nov 2026; **[OPEN]** Ana Sofia's confirmation is not recorded.

| Slice | David | Ana | Integration point |
|---|---|---|---|
| 1 — Intrusion, no threads | `IntrusionFsm`, `AlarmLogic` (minimal) | `SimGpio`, `DebouncedInput`, `SimPwm`, `OutputPolicy`, `AlarmOutputs` | Together: simple loop in `main`. Door opens → intrusion tone |
| 2 — Concurrency | `BlockingQueue<T>`, `WorkerThread` (with `PeriodicThread`, `QueueThread<T>`, DEC-020), `AlarmControllerThread` | `SafetySensorsThread` | 2 threads + EventQueue working |
| 3 — Fire | `FireFsm` | MQ-2 in `DebouncedInput` (5 readings, warm-up); fire tone sequences | Smoke → `FIRE_ALARM`; fire has priority |
| 4 — PIN and keypad | `PinGuard`, `PinHasher` | `KeypadScanner`, `PinEntry`, `LocalInputThread` | PIN on the keypad disarms; lockout |
| 5 | **Persistence:** `Database`, `EventStore`, `PinStore` (DEC-024; `CommThread` moved to slice 6) | **Power** (formerly slice 7): `IPowerSensor` + simulated INA219, `PowerSupplyMonitor`, `PowerFsm`, `PowerMonitorThread`, RGB | Events stored (L1 storage tests); simulated power failures |
| 6 | **MQTT:** `CommThread`, `MqttLink`, `Protocol`, `OutboxPublisher`, broker configuration (DR-9) | **Real hardware:** real `GpioLines`, `PwmDevice`, `Ina219`; breadboard bring-up | Pi side of MQTT working against the local Mosquitto (L2 tests), without `main` (DEC-025, 1); real parts working on the Pi |
| 7 — Robustness | `HealthMonitor`, `Watchdog`, `main` (composition root), SIGTERM | FAULT of each hardware component; degraded start-up on the hardware side | Watchdog and failures tested |
| 8 | **Flutter app** and EMQX | Protoboard, enclosure, L3 tests, real-time measurements | Acceptance tests on the Pi with the app |

---

## N. Unresolved questions and uncertainty

### N.1 Open technical questions

| # | Question | Evidence | Next step |
|---|---|---|---|
| N-1 | ~~DISCONNECT 0x04 through Paho~~ | ~~Decided by DEC-012 (12.1): no DISCONNECT on a planned stop~~ **Decided again by DEC-025 (12):** DISCONNECT 0x04 with v5 options; verified with Mosquitto (L2, 21 Dec) | — (AT-15 verified with EMQX at L2, 21 Dec; L3 left) |
| N-2 | ~~Leave SAFE_STATE when mains returns?~~ | **Decided by DEC-012 (12.2):** controlled reboot | — |
| N-3 | Does the HAT cut its output at full discharge and restore it on charge? | Condition of 5b.3 | First HAT test |
| N-4 | ~~Driver UAPI struct layout~~ | N = 8 and the stop rule decided by DEC-012 (12.4) | **Written by Ana in `driver/vigil_pwm_uapi.h` (`a06b9f6`, 16 Dec):** `vigil_pwm_seq` {channel, count 0–8, repeat, 8 × `vigil_pwm_step` {frequency_hz, duration_ms, duty_percent}}, 100 bytes; limits 20–20 000 Hz (0 = silent), duty ≤ 50 % on the speaker, 1–60 000 ms. To be copied into Guide v2 §8 |
| N-7 | INA219 current sign and mains thresholds | Proposal | Measure |
| N-8 | MQ-2 warm-up; PBKDF2 iterations and the time of one check at FIFO 80 (a change_pin does two) | Defaults | Measure on the Pi. If one check takes > 50 ms: split the second hash into a later step, or an incremental PBKDF2 (DEC-023 plans B) |
| N-9 | IR model, output type, LOW level | 7.2 works for both types | Measure (possible now) |
| N-10 | Laboratory scope / logic analyser | Unknown | Ask the lab |
| N-11 | Enclosure dimensions | — | Check before buying |
| N-12 | ~~EMQX deployment state~~; does the Buildroot image boot? | EMQX running and tested (21 Dec); it stops by itself when unused and is started again in the console. Image not checked | Check the image |
| N-13 | EMQX Serverless limits on the number of users and authorization rules (how many homes one deployment holds) | Not verified (DEC-015); free-tier share per home ≈ 13 % is an estimate | Check in the EMQX console when finishing the deployment |
| N-14 | Maximum session expiry EMQX Serverless grants to MQTT 5 clients; does `mqtt5_client` expose the granted value from CONNACK? | Not verified (DEC-016) | Check in the first app connection test against EMQX |
| N-15 | Duplicate enums with the same values: `FireStatus` / `PowerStatus` (`core/CommCommand.hpp`, status snapshot) and `FireState` / `PowerSource` (`logic/States.hpp`, logic and `OutputPolicy`) | Found on 28 Nov; both compile side by side | ~~Decide with Ana whether to keep one pair~~ **Decided by DEC-022 (6):** both pairs kept, translated by `toFireStatus()` (`toPowerStatus()` in slice 5) |
| N-16 | Key beep on every key press (AT-23, ≤ 100 ms): no event reports a key press to the controller; only the PIN result and the button beep | Found 10 Dec | Answered in code by Ana with `EVT_KEY_PRESSED` (`5fe562a`, 14 Dec), without a decision record (DR-13) |
| N-17 | Wall-clock time before NTP: the Pi 4 has no RTC, so events written before chrony synchronises carry a wrong time | Found 15 Dec (DEC-024); whether the image has `fake-hwclock` or equivalent is not checked | Check the image; decide whether to wait for the first sync or accept it (the app orders by arrival) |
| N-18 | `LOW_BATTERY` stores the voltage in `details` (`"6.68 V"`). Since 15 Dec `Event.millivolts` carries it from `PowerMonitorThread` to the controller, but `RecordEvent` and `EventStore::append()` have no field for it | Found 15 Dec (DEC-024); partly answered by `6b4dff2` | Decide with Ana when `PowerFsm` is designed |
| N-19 | ~~Does EMQX refuse a forbidden SUBSCRIBE with 0x87?~~ | **Answered 21 Dec: yes, 0x87.** Mosquitto 2.0.18 grants it and never delivers | — |
| N-20 | `IGpioInput::read()` cannot report a failure: how does a line that fails after the start-up give a FAULT? | Found 21 Dec (DEC-027); today only a failure at start-up is reported | Decide with Ana when `GpioLines` is written |
| N-21 | Is `/dev/watchdog` enabled in the image, and not used by another program (BusyBox `watchdog`)? | Nothing about it in `buildroot/` (21 Dec) | Check on the Pi |

### N.2 Unverified assumptions

- C-1…C-7 match the official syllabus (not available).
- RGB LED part number CEL03119 (Hardware Context) vs Botnroll 417 (old Project instructions).
- The 88-slide deck is edited in Google Slides (its export contains "Google Shape" identifiers).
- A Figma Make prototype of the app exists (GUI document).
- Ana agrees with DEC-001…DEC-011.
- The Pi 4's Cortex-A72 has no ARMv8 cryptographic extensions, so PBKDF2 runs without SHA instructions (check `grep sha2 /proc/cpuinfo`; DEC-023).
- The Buildroot SQLite is built with `THREADSAFE=1` (no override in `package/sqlite/sqlite.mk`; the laptop library reports it); not checked on the built image (DEC-024).
- SQLiteCpp 3.3.1 (laptop) and 3.3.3 (Pi) behave the same for the functions used (DEC-024).
- inih 55 (laptop) and 62 (Pi) behave the same for the functions used (DEC-027).

### N.3 Obsolete or contradictory sources (do not implement from them)

| Source | What is wrong now |
|---|---|
| Project instructions (before consolidation) | PIR, four custom drivers, red LED on GPIO26, RGB on 4/13/19, 3-table database, `VigilSystem`/`DelayTimer`/`AlarmActuator` classes, "transition to Design" |
| Repo `CLAUDE.md` and `README.md` (4 Nov) | The Guide as source of truth, "do not redesign", old thread names, link to a missing `NEXT_3_HOURS.md` |
| Implementation Guide (both copies, 4 Nov) | 9 threads, epoll/timerfd, command queues, Supervisor, `PENDING_NOTIFICATION`, `get_events`, netlink, battery %, power-off, start DISARMED, 5 min auth retry, 8 driver patterns, RGB active-low. The two copies also differ from each other on the RGB circuit |
| Design Decisions Record (2 Nov) | Superseded items in §G.3 |
| Revision Plan (4 Nov) | Numbering of a 71-slide deck; proposals partly rejected |
| Class / Package diagrams, Class Diagrams for Slides | Superseded by DEC-003b |
| Data Storage / ERD / Cloud updates (2 Nov) | 3-table ERD; asks for an "ONT" box and "recommended UPS" on the cloud slide, while Guide §2.4 lists them as declined. **[OPEN]** Which version is in the current deck was not checked |
| MQTT Broker Selection (27 Oct), GUI Design (31 Oct) | Outbox for alerts only, `get_events`, 5 min retry, battery %, "last seen", reconnection summary |
| Hardware Context (31 Oct) | RGB sunk directly by GPIOs, IR interface, "PIR" label, list of owned parts |
| Work Log (3 Nov) | History; its 28 issues are partly resolved by the decisions |

All Claude Project documents in this table are archived in `docs/archive/` (index: `docs/archive/README.md`) and were removed from the Claude Project on 9 Nov 2026.

### N.4 Information that could not be recovered

The full list CON-01…CON-19; the original ten global working rules; the detailed Phase 2 comparison with G4 and G9; earlier conversations (2–5 Nov); `NEXT_3_HOURS.md`; "Threads Implementation Class Plan (3h)"; "Design Deck: Changes To Make (31 Oct)".

### N.5 Main risks

| Risk | Mitigation |
|---|---|
| Schedule: the implementation phase ends ≈ 27 Dec; the hardware classes, `PowerFsm`, the app and every L3 test are missing | Hardware classes and the image first; app prototype early |
| Purchases on the critical path | Order this week; test the HAT first |
| HAT does not restore power after cut-off | First HAT test; fallback decision ready |
| Foreground service with MQTT in an isolate | Prototype early |
| Only one copy of the repository, no remote | Add a remote (suggestion M.3) |
| Decisions approved by one of two team members | Ana's review |
| Library versions differ between laptop and Pi | Paho is built for the laptop from the Buildroot sources (DEC-025); SQLiteCpp (3.3.1 / 3.3.3), nlohmann (3.11.3 / 3.12.0) and OpenSSL still differ: the cross-build and L3 are the final check |
| Public default PIN (DEC-027) and weak EMQX passwords | Change both before the demonstration |
| Documentation drift between the repo and the Project | Maintenance procedure (§O, Guidelines) |

---

## O. Collaboration rules (summary)

Full rules in `VIGILSYSTEM_GUIDELINES.md` (project-specific) and in David's personal preferences in Claude (global rules).

1. **David decides.** Claude is not authorized to modify, create, delete, replace or restructure any project file without David's explicit approval: code, architecture, hardware, requirements, presentations, documents, diagrams, configuration, tests, commits and installations.
2. **Before any change:** state the problem, why it matters, the alternatives (including keeping the current solution), trade-offs, consequences and a recommendation; then ask for authorization. Approval of one change is not approval of others. **Approving a decision is not authorization to execute it.**
3. **Architectural proposals** include a SOLID Impact Analysis (§F.1) and use the decision format (problem, current solution, alternatives A/B/C, recommendation, risks, decision, status). Features are classified Keep / Simplify / Postpone / Remove.
4. **Honesty:** distinguish facts, assumptions and proposals; never invent explanations or decisions; challenge decisions with arguments; report technical problems instead of silently changing the design; never conceal uncertainty.
5. **Settled decisions** (§G) are reopened only for a new problem and with authorization.
6. **Language:** conversation in European Portuguese with English technical terms; project documentation and slides in technical English.
7. **Diagrams:** draw.io (editable `.drawio` plus SVG/PNG exports); never modify existing diagrams without authorization.
8. **SOLID** is mandatory and applied pragmatically.
9. **Documentation maintenance:** when a decision is complete, Claude lists the documentation changes it implies and asks for approval; nothing is edited autonomously (the earlier standing authorization was revoked by DEC-011). Every update bumps the version and date of this document and is mirrored between the repository and the Claude Project.
10. **Never commit secrets**; no git commit unless David asks.

---

## Appendix A — Documentation map (target structure after consolidation)

```
VigilSystem/                                  (repository = canonical copy; Claude Project mirrors it)
├── CLAUDE.md                                 local only, not in git (DEC-017)
├── VIGILSYSTEM_MASTER_CONTEXT.md             this document (SSOT)
├── VIGILSYSTEM_GUIDELINES.md                 working rules, SOLID, draw.io, maintenance procedure
└── docs/
    ├── IMPLEMENTATION_GUIDE.md               detailed specification (banner now; v2 later)
    ├── hardware/HARDWARE_CONTEXT.md          hardware specification v2
    ├── presentation/DESIGN_DECK_CHANGES.md   Phase 4 deck change plan (English)
    ├── design/                               deck PDF, broker-selection .docx
    └── archive/                              superseded documents with a banner
```

## Appendix B — Glossary

| Term | Meaning |
|---|---|
| Alert | Event published on `alert`; produces a phone notification |
| Log event | Event published on `event`; list only |
| Outbox | `EVENT_LOG.status` = `PENDING` until PUBACK, then `SENT` |
| `event_id` | `EVENT_LOG.id` |
| `home_id` | Identifier of one home in `vigil.conf` (default `home1`); used in the topics `vigil/<home_id>/…` and the MQTT usernames (DEC-015) |
| Safe state | Below 6.4 V: SHUTDOWN alert, database closed, system keeps running until the HAT cuts power |
| Deadline | A point in time held by `AlarmLogic` (exit, entry, silence, lockout) or by `AlarmOutputs` (warning restore after a beep, DEC-019) |
| Heartbeat | Monotonic time of a thread's last loop iteration, read by `main` and compared with that thread's timeout (DEC-020) |
| Overrun | A periodic release skipped because the previous tick ran past it; counted by `PeriodicThread::overruns()` (DEC-020) |
| Rejected push | A `tryPush()` refused because the queue is full or closed; counted by `BlockingQueue::rejected()` and logged by `main`, never by the producer (DEC-021) |
| Guard | Condition checked when an event arrives; the transition fires only if it is true (e.g. `[no fire alarm]`). Guards on another FSM's state are evaluated by `AlarmLogic` and passed in as values (DEC-022) |
| PinDigits | The digits of one PIN attempt inside an `Event`; wipes itself when moved or destroyed (DEC-023) |
| Lockout | 5 min after the 5th consecutive wrong PIN, during which no PIN is checked (§E.4, `PinGuard`) |
| Function-try-block | A function whose whole body is the `try` block, followed by its `catch` clauses; every public storage function has this form, so no exception can leave it (DEC-024) |
| Single owner | An object used by one thread at a time and handed over at thread start or join (the `Database`, DEC-024) |
| Request number (`requestRef`) | The number an `Event` carries instead of the app's `request_id`; `CommThread` maps it back in a ring of 16 slots (DEC-025) |
| Polling (Comm) | `CommThread` asks the MQTT client at every wake-up (≤ 100 ms) instead of receiving callbacks (DEC-025) |
| Jitter | A random part of a retry wait, so many clients do not retry at the same instant (DEC-025) |
| DISCONNECT 0x04 | MQTT 5 "disconnect with Will message": the broker publishes the Last Will at once (DEC-025) |
| Composition root | `main()`, where real or simulated objects are created and injected |
| Degraded mode | Running with a failed component after one FAULT alert |
| Neutral object | Takes the place of a component that failed; same interface, does nothing (DEC-027) |
| Magic close | Writing `V` before closing `/dev/watchdog`: the only way to turn it off (DEC-027) |
| Last Will | Message the broker publishes when the Pi disappears without a normal disconnect |
| L1 / L2 / L3 | Test levels: laptop unit, laptop integration, Raspberry Pi |

## Appendix C — Change log

| Version | Date | Change | Approved by |
|---|---|---|---|
| 0.9 (draft) | 2026-11-09 | First consolidation (DEC-001…DEC-011, audit of documents and repository) | — |
| 1.0 | 2026-11-09 | Draft approved; DEC-012 added (delegated decisions); Phase 4 change plan referenced | David (DEC-012 delegated to Claude) |
| 1.1 | 2026-11-09 | Distributed to the repository and the Project; old Project documents archived and removed; DEC-013 (Phase 4 presentation decisions); §0.4, §B.8, §G.1, DEC-003b/004/006/008/010 notes, §H, §J, §J.1 (DR-4, DR-5), §K.2, §L.2, §L.4, §L.5, §M, §N.3 updated | David |
| 1.2 | 2026-11-14 | DEC-014 (intrusion `ALARM_SILENCED` log event removed): header, §0.3, §E.4, §G.1, §G.2, §G.3 (D-41), §H (row 25), §I.4, §J.1 (DR-8, resolved the same day: Implementation Guide and `DESIGN_DECK_CHANGES.md` updated for DEC-014) | David |
| 1.3 | 2026-11-14 | DEC-015 (Pi and broker ready for several homes, app for one home): header, §0.3, §A.3, §B.7, §C.3, §E.3, §E.7, §E.8, §G.1, §G.2, §G.3 (D-20, D-40), §I.1–§I.3, §I.7, §I.8, §J.1 (DR-9, DR-10), §K.2 (AT-16), §L.5, §M.1, §N.1 (N-13), Appendix B. Implementation Guide validity box and `DESIGN_DECK_CHANGES.md` v1.3 updated in the same batch. Stale version references corrected the same day in §J (Documentation row: v1.1 → v1.3) and §L.4 (`DESIGN_DECK_CHANGES.md` v1.1 → v1.3); pasting of the Project instructions and global working rules marked done in §J, §J.1 (DR-5) and §M.1 (confirmed by David) | David |
| 1.4 | 2026-11-14 | DEC-016 (app MQTT session handling: subscribe after every CONNACK; 7 days requested, granted value used): header, §0.3, §G.1, §G.2, §I.2, §I.5, §N.1 (N-14) | David |
| 1.5 | 2026-11-18 | DEC-017 (`CLAUDE.md` removed from git, kept local): header, §G.1, §J (Documentation row), Appendix A. `README.md` and `VIGILSYSTEM_GUIDELINES.md` v1.2 updated in the same batch. New §M.4 (work split by slice between David and Ana) | David |
| 1.6 | 2026-11-28 | DEC-018 (`BlockingQueue` contract and implementation): header, §0.3, §E.2, §G.1, §G.2, §J (status as of 28 Nov: `core`, `IntrusionFsm`, Ana's output and device classes, threads), §J.1 (DR-11), §K.4 (L1 results), §M.1, §M.3 (`-Werror` suggestion), §N.1 (N-15). `VIGILSYSTEM_GUIDELINES.md` v1.3 updated in the same batch (§6: namespace style, no document references in code comments) | David |
| 1.7 | 2026-11-28 | DEC-019 (`AlarmLogic` contract, slice 1): header, §0.3, §C.5, §E.2, §E.4, §G.1, §G.2, §J (`AlarmLogic` implemented; `OutputPolicy` fix), §K.4 (60/60), §M.1, §M.2 (Ana's agreement), §M.3 (`requestRef` suggestion), Appendix B | David |
| 1.8 | 2026-12-02 | DEC-020 (thread base classes, slice 2; `onStop()` recorded as David's own request): header, §0.3, §E.1, §E.3, §E.7, §F.4, §G.1, §G.2, §J (status as of 2 Dec: thread bases implemented; `ff414a9` committed; remote configured; documentation and change-plan versions), §J.1 (DR-11 partly resolved), §K.4 (90/90), §L.4 and §L.5 (change plan v1.4), §M.1, §M.2 (inform Ana), §M.3 (`FAULT(THREAD)` suggestion; git remote partly done), §M.4, Appendix B. `DESIGN_DECK_CHANGES.md` v1.4 updated in the same batch | David |
| 1.9 | 2026-12-08 | DEC-021 (`AlarmControllerThread`, slice 2; amends DEC-018 (7)): header, §0.3, §E.1, §E.2, §E.7, §G.1, §G.2 (DEC-018 marked, DEC-021 added), §J (status as of 8 Dec, including Ana's work of 5–6 Dec; documentation version), §J.1 (DR-11), §K.4 (102/102), §M.1, §M.2, Appendix B. `CLAUDE.md` (local) updated in the same batch; no change to `DESIGN_DECK_CHANGES.md` or the Implementation Guide | David |
| 1.10 | 2026-12-09 | DEC-022 (`FireFsm`, slice 3; amends DEC-004 4.1 b for the MQ-2; closes N-15): header, §0.3, §C.5, §E.3, §E.4, §E.7, §G.1, §G.2 (DEC-004 marked, DEC-022 added), §J (status as of 9 Dec; documentation version), §K.2 (AT-10), §K.4 (124/124), §L.4 and §L.5 (change plan v1.5), §M.1, §M.2, §N.1 (N-15), Appendix B. `DESIGN_DECK_CHANGES.md` v1.5 and `CLAUDE.md` (local) updated in the same batch; Implementation Guide unchanged | David |
| 1.11 | 2026-12-10 | DEC-023 (PIN checking, slice 4): header, §0.3, §C.5, §E.2, §E.3, §E.4, §E.7, §G.1, §G.2, §J (slice 3 committed; slice 4; documentation version), §K.4 (159/159), §L.4 and §L.5 (change plan v1.6), §M.1, §M.2, §M.3, §N.1 (N-8, N-16), §N.2, Appendix B. `DESIGN_DECK_CHANGES.md` v1.6 and `CLAUDE.md` (local) updated in the same batch; Implementation Guide unchanged | David |
| 1.12 | 2026-12-21 | DEC-024 (storage, slice 5): header, §0.3, §E.3, §E.5, §E.7, §G.1, §G.2, §J (status as of 21 Dec: storage committed in `497970e`; slice 4 committed; Ana's commits of 11–21 Dec: `baselineInactive`, `SafetySensorsThread`, `LocalInputThread`, `PowerMonitorThread`, `PinEntry`, driver, Buildroot kernel fragment and init script), §J.1 (DR-11 resolved; DR-12…DR-19: divergences and problems in Ana's commits, recorded only, code unchanged at David's request), §K.4 (189/189), §L.4 and §L.5 (change plan v1.7), §M.1, §M.2, §M.3, §M.4 (`CommThread` moved to slice 6), §N.1 (N-4 answered, N-16 answered in code, N-17, N-18), §N.2, Appendix B. `DESIGN_DECK_CHANGES.md` v1.7 and `CLAUDE.md` (local) updated in the same batch; Implementation Guide and Guidelines unchanged | David |
| 1.13 | 2026-12-21 | DEC-025 (MQTT on the Pi, slice 6; amends DEC-012 12.1): header, §0.3, §C.3, §C.4, §C.6, §E.1, §E.2, §E.3, §E.4, §E.7, §E.8, §F.4, §G.1, §G.2 (DEC-005b and DEC-012 marked, DEC-025 added), §I.1, §I.2, §I.5, §I.6, §J, §J.1 (DR-1, DR-3, DR-9), §K.1, §K.4, §M.1, §M.3, §M.4, §N.1 (N-1, N-19), §N.2, §N.5, Appendix B. `DESIGN_DECK_CHANGES.md` v1.8, the Implementation Guide validity box and `CLAUDE.md` (local) updated in the same batch | David |
| 1.14 | 2026-12-21 | DEC-026 (retry of refused sensor and power events, DR-12) and DEC-027 (`main`, slice 7; amends DEC-021 (6) and the stop order): header, §0.3, §C.6, §E.2, §E.3, §E.4, §E.5, §E.7, §E.8, §F.3, §G.1, §G.2 (DEC-018, DEC-021 and DEC-023 marked, DEC-026 and DEC-027 added), §I.1, §I.8, §J (EMQX and `main` rows), §J.1 (DR-2, DR-9, DR-12, DR-15, new DR-20), §K.1, §K.4, §L.4 and §L.5 (change plan v1.9), §M.1, §M.2, §N.1 (N-1, N-12, N-19, new N-20 and N-21), §N.2, §N.5, Appendix B. `DESIGN_DECK_CHANGES.md` v1.9, the Implementation Guide validity box, `cloud/README.md` and `CLAUDE.md` (local) updated in the same batch | David |
