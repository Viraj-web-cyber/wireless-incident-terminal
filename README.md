# Wireless Incident Detection and Classification Terminal

**Domain:** Advanced IoT & Digital Evidence Forensics

An ESP32-S3 prototype that listens to 802.11 (Wi-Fi) management frames on one channel,
counts them every second, and classifies predefined wireless security events. Incident
records can be protected with a SHA-256 hash chain so that any later edit is detectable.

## Objective

Detect predefined wireless security events and classify them.

## Detected event classes

| Class | Rule (checked every second) |
|---|---|
| `DEAUTH_FLOOD` | deauthentication frames >= 10 per second for 3 seconds in a row |
| `PROBE_BURST` | probe requests >= 15 per second for 3 seconds in a row |
| `AUTH_FLOOD` | authentication frames >= 20 per second for 2 seconds in a row |
| `BEACON_FLOOD` | beacon frames >= 120 per second for 2 seconds in a row |
| `NORMAL` | none of the above |

The thresholds come from a recorded baseline of normal traffic (`baseline_normal.csv`).
Requiring several seconds in a row means one short burst, such as a phone reconnecting,
does not raise an alarm.

## Hardware and software

- ESP32-S3 Dev Module, USB data cable
- Arduino IDE 2.x with the "esp32 by Espressif Systems" board package
- An authorised 2.4 GHz test network (phone hotspot)
- Python 3 for analysis (planned)

## Files

| File | Purpose |
|---|---|
| `detection.ino` | Main firmware: frame capture, per-second counters, classifier, CSV output over serial |
| `hash_demo.ino` | Integrity demonstration: 3-record SHA-256 hash chain, then a tamper test |
| `dataset_timestamped.csv` | Labelled dataset with PC clock time, 386 rows |
| `baseline_normal.csv` | Normal-traffic recording used to set thresholds, 409 rows |

Note: Arduino IDE needs each `.ino` file inside a folder with the same name. When you open a
downloaded `.ino`, the IDE offers to create that folder for you.

## How to run

1. Install the ESP32 board package and select **ESP32S3 Dev Module**. Enable **USB CDC On Boot**.
2. Scan for your test network's channel, then set `#define CHANNEL` in `detection.ino`.
3. Upload, then open the Serial Monitor at **115200 baud**.
4. Each second the board prints: `sec,total,beacon,probe,auth,deauth,disassoc,class,source`.
5. To test the classifier, type `d`, `p`, `a` or `b` in the Serial Monitor. This injects **simulated**
   counts for 5 seconds (deauth, probe, auth or beacon). Those rows are labelled `SIM`.
6. Run `hash_demo.ino` to see the integrity check: `CHECK 1: OK`, then after one value is edited,
   `CHECK 2: TAMPER DETECTED at record 2`.

## Dataset

`dataset_timestamped.csv` was recorded on the Serial Monitor with the PC clock enabled
(`pc_time`, hh:mm:ss.mmm). Columns: `pc_time, sec, total, beacon, probe, auth, deauth, disassoc, class, source`.

`source = REAL` rows are live captures. `source = SIM` rows contain injected counts and test the
classifier logic. They are **not** captured attacks.

## Results (from `dataset_timestamped.csv`)

| Measure | Result |
|---|---|
| Rows | 386 (366 real, 20 simulated) |
| False alarms on real traffic | 0 of 366 |
| Incident bursts detected | 4 of 4 (deauth, probe, auth, beacon) |
| Detection delay | 2 seconds for deauth and probe, 1 second for auth and beacon |
| Row-level accuracy | 98.4% (6 rows missed, all in the first seconds of a burst) |

The misses are the rows before the persistence rule is satisfied, so they are the expected delay.
Highest real values seen: probe 28, deauth 5, auth 1, beacon 80 per second.

## Limitations

- The ESP32-S3 only sees 2.4 GHz, and only the channel it is tuned to.
- Incident rows are simulated counts, not captured attacks.
- `sec` restarts at 0 on every reboot. Real time comes from the PC clock in the logged file.
- Tests used only an authorised network owned by the author.

## Status

Done: frame capture, baseline, classifier, labelled dataset, hash-chain integrity demo.
Planned: Python analysis, phone dashboard, report, demo video.
