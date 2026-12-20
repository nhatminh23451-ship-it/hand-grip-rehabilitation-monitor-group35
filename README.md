# Hand Grip Rehabilitation Monitor — Group 35

ESP32 + HX711 course-project prototype with phone guidance, squeeze/release and
hold/release exercises, local session history and Firebase synchronisation.

## Source files

- [Current firmware](firmware/bai_tap_luc_tay_giu_lich_su/bai_tap_luc_tay_giu_lich_su.ino)
- [Editable exercise page](firmware/bai_tap_luc_tay_giu_lich_su/web_ui.html)
- [HTML embedding helper](firmware/bai_tap_luc_tay_giu_lich_su/embed_web.py)
- [Earlier sketch named in the instructor feedback](legacy/bai_tap_luc_tay_dien_thoai/bai_tap_luc_tay_dien_thoai.ino)
- [Caregiver history page](caregiver.html), [Firebase public configuration](firebase-config.js)
- [Realtime Database rules](database.rules.json)

The two sketches are separate versions. Compile only the sketch in the selected
folder. The current sketch already embeds the exercise page and is the version
to use for the current project.

## Hardware and wiring

| ESP32 | HX711 |
| --- | --- |
| 3V3 | VCC |
| GND | GND |
| GPIO32 | DT / DOUT |
| GPIO33 | SCK / CLK |

Connect the load cell bridge to HX711 E+, E-, A+ and A- by its terminal
identification. Check the actual sensor wiring rather than assuming wire colours.
The verified supply is the ESP32 USB connector powered from a laptop.

The grip uses two 90 × 26 × 2 mm metal plates, a reported 23 mm inner gap and
70 mm bolt-centre spacing. The assembled force-transfer path requires validation.

## Build and upload

1. Install Arduino IDE and the ESP32 board package **3.3.12**.
2. Install **HX711 Arduino Library 0.7.5** (Bogdan Necula / Andreas Motl).
3. Download this repository and open
   `firmware/bai_tap_luc_tay_giu_lich_su/bai_tap_luc_tay_giu_lich_su.ino`.
4. Select **ESP32 Dev Module** and the detected Silicon Labs CP210x port.
   The development computer used COM5; another computer may use another number.
5. Close Serial Monitor / Serial Plotter if the port is busy, then upload.
6. Open Serial Monitor at **115200 baud**. The sketch prints `Raw:...,Baseline:...`.

If the CP210x USB port is missing, install the Silicon Labs CP210x driver for
the computer. After changing `web_ui.html`, run `python embed_web.py` in the
sketch folder, then compile and upload again. Python is not required to upload
the existing sketch.

## Phone setup

1. Power the ESP32 and release the grip while its 20-sample baseline is acquired.
2. Flash this firmware on the ESP32. On first boot the device generates its setup Wi-Fi key and keeps it across restarts. Send `?` over USB Serial Monitor at 115200 baud in private, then join **LucTay_ESP32** on the phone. If the phone saved an earlier key, forget the network and reconnect. Close the monitor after setup and open a fresh capture before recording measurement evidence.
3. Open **http://192.168.4.1**, enter the home 2.4 GHz Wi-Fi details and note the
   ESP32 home-network address displayed by the setup page.
4. Reconnect the phone to that same home Wi-Fi and open the ESP32 address.
5. Select a mode and target, press Start and follow the on-screen instructions.

The public AP password is a prototype default. Home-network credentials are
entered at runtime and stored on the ESP32 using Preferences; they are not
hard-coded in the uploaded source.

## Exercise logic and displayed units

The training level is **M = abs(Raw - Baseline) / 1000**. It is dimensionless.
The divisor is a display scale, not a validated counts-per-newton calibration.
Level 8 means an 8,000-count difference from baseline; its force in N is undetermined.

- **Squeeze/release:** two samples at M >= T request release and a phone beep.
  Two samples at M <= T - 1 complete one repetition.
- **Hold/release:** after reaching T, keep M >= T for the selected 1–30 seconds.
  A below-target sample resets the attempt. After a successful hold, release to
  T - 1 or below for two samples to complete the repetition.
- A session ends at **10 completed repetitions**. Reaching the target alone does
  not complete a repetition.

Use the prescribed grip position and unchanged fixture when comparing sessions.
Compare the same mode, target and hold setting. Session history supports review
of exercise performance; clinical recovery or absolute force accuracy has not
been established.

## History and Firebase

The patient browser stores local history and exports CSV. While the page is open,
it forwards unsynchronised records to Firebase over the Internet. The ESP32 does
not directly upload the session to Firebase. Closing the phone page can stop
guidance and synchronisation.

Caregiver page: **https://ckdt-8b48a.web.app**. The prototype uses the same dedicated
family application account on the patient and caregiver pages. Realtime Database
rules restrict records to the authenticated account's UID.

Firebase web configuration identifies the public application and is included in
the browser source. It is not an account password or an administrator credential.
No Google OAuth tokens, account passwords or service-account private keys are included.
For an independent deployment, configure your own Firebase project and deploy its
authentication and database rules before using it.

## Verification status and known limits

The firmware snapshot was compiled and uploaded on 10 December 2026 using the
versions above. It used 953,928 bytes of flash and 47,512 bytes of static RAM.
Recorded serial samples demonstrated acquisition. Separate cloud-service tests
checked registration/login, own-account read/write and denied cross-account access.

The operator later reported that practical squeeze/release behavior matched the
illustrated exercise sequence. A timestamped per-cycle record and raw readings
for that trial were not supplied. The operator also reported intermittent
stuttering in the hold-time display. The ESP32 uses `millis()` for hold elapsed
time; the phone displays values returned by polling. Display stutter does not by
itself establish a measured error in hold duration. No timing fix is claimed here.

Reference-force calibration, repeatability/drift measurements and measured USB
power-bank voltage/runtime remain outstanding. No hypothetical calibration or
illustrative raw counts are presented as physical measurements.

See [NOTICE.md](NOTICE.md) for source attribution and the HX711 library licence.
