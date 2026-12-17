# PC Waker

Turn a PC on, off or reset it from anywhere, even behind CGNAT, using an ESP32-S3 (N16R8), ESPHome, Tailscale and Telegram.

> **Disclaimer:** Use at your own risk. This connects to your motherboard. Wrong wiring can damage the PC or ESP32. Header voltages and polarity differ between motherboards, so measure yours first. Force off and reset can lose data. Tailscale support comes from the unofficial community component [esphome-tailscale](https://github.com/Csontikka/esphome-tailscale). This project is not affiliated with Tailscale, Telegram, Espressif or ESPHome.

## Features
- Wake-on-LAN, and smart wake (WoL, then a power button tap if still off after 90 s)
- Power tap, 5 s force off, reset, custom 0.1–10 s hold
- PC power status and Telegram alerts
- Mobile-friendly dashboard with password manager support
- Case buttons keep working

## Parts
- ESP32-S3 N16R8 board, USB data cable, separate 5 V USB charger
- 2× BC547, 1× 2N3906
- 2× 1 kΩ, 5× 10 kΩ, 1× 68 kΩ
- Breadboard, jumper wires, multimeter

## Prepare the PC
1. Enable Wake-on-LAN in the BIOS and the OS. Use wired Ethernet.
2. Note the wired adapter's MAC address.

## Wiring
Shut down, unplug the PSU and press the case power button to discharge. Transistor pinouts (BC547 and 2N3906) below are with the flat face toward you, legs down. Check your datasheet.

**Power and reset** (BC547 pinout: collector, base, emitter)

| Connection | Power | Reset |
|---|---|---|
| GPIO → 1 kΩ → base | GPIO4 | GPIO5 |
| Base → 10 kΩ → emitter | yes | yes |
| Collector | PWR_SW+ | RESET_SW+ |
| Emitter and ESP32 GND | PWR_SW− | RESET_SW− |

Connect each case button in parallel with its transistor.

**Power status** (2N3906 pinout: emitter, base, collector)
- Emitter → 3V3
- Base → 68 kΩ → emitter
- Base → 10 kΩ → PLED−
- Collector → GPIO6, and → 10 kΩ → GND
- PLED+ stays unconnected

This assumes PLED− reads about 0 V when the PC is on and floats (about 2–3 V) when off. Sleep shows as off. If your board differs, do not use this circuit as is.

### Measured readings
Motherboard: `GIGABYTE B550M DS3H R2`. Case LED unplugged, black probe on case metal.

| PC state | PLED+ (V) | PLED− (V) |
|---|---|---|
| PSU just switched on | 5.06–5.07 | 3.06, drifting down to 2.26 |
| Windows or CachyOS on | 4.97 | −0.02 |
| Windows sleep | 5.08 | drifting, about 2.05–3.17 |
| Shut down from Windows | 5.09 | 2.01–2.24 |

CachyOS sleep did not work on this PC (readings stayed the same as on).

## Configure
1. Install Python, then `py -m pip install "esphome==2026.11.*"` (use `python3` on Linux). 2026.12 did not build with the Tailscale component.
2. Copy `secrets.yaml.example` to `secrets.yaml` and fill in every value. Never commit `secrets.yaml`.
3. Tailscale: create an auth key in the admin console (Settings → Keys).
4. Telegram: create a bot with @BotFather. Send it a message, then open `https://api.telegram.org/bot<BOT_TOKEN>/getUpdates` and copy the number at `"chat":{"id":`. Do this before the ESP32 starts polling.
5. If you use different GPIOs, change them in `pc-waker.yaml`.

## Flash
Run `py -m esphome run pc-waker.yaml`. Use USB the first time and over-the-air afterwards. Then disable key expiry for the device in Tailscale (tagged devices have it off by default).

## Use
- **Dashboard (default):** `http://<TAILSCALE_IP>`
- **Fallback page (device details, log, updates):** `http://<TAILSCALE_IP>:8080`

> **Note on ports:** the dashboard uses port 80, so the built-in ESPHome page is on 8080. If Wi-Fi fails, join "PC-Waker Setup" and open `http://192.168.4.1:8080`. The setup page may not pop up by itself.

### Dashboard buttons
| Button | What it does |
|---|---|
| Large round button | Shows "PC is on" or "Wake". Runs smart wake; does nothing if the PC is on |
| Send WoL only | Sends the Wake-on-LAN packet |
| Power tap | Presses power for 0.5 s (usually wake, sleep or shut down, per OS settings) |
| Force off | Holds power for 5 s, after confirmation |
| Reset | Presses reset for 0.5 s, after confirmation |
| Hold power | Holds power for the seconds entered (0.1–10), after confirmation |

The fallback page has the same actions **without confirmations**.

### Telegram commands
| Command | What it does |
|---|---|
| `/help` | Lists the commands |
| `/status` | Says whether the PC is on, or off/asleep |
| `/smartwake` | WoL, then a power tap if still off after 90 s |
| `/wake` | Wake-on-LAN only |
| `/tap` | Short power button press |
| `/force confirm` | Holds power for 5 s |
| `/reset confirm` | Presses reset |
| `/hold 3` | Holds power for 3 s (0.1–10) |

After a dashboard action, Telegram messages are muted for 3 minutes (a Telegram command ends the mute). The bot also messages you when it starts and when the PC's power state changes. Commands sent while the ESP32 is offline are ignored.

Test every control at home, with nothing unsaved, before relying on it.

## Security
- Traffic is plain HTTP, encrypted only when it goes over Tailscale. Never port-forward or expose it publicly.
- Use unique passwords. Sign-ins are cleared when the ESP32 restarts.
- Anyone with the bot token or access to your Telegram account may be able to interfere. Revoke leaked tokens.

## Troubleshooting
- Wi-Fi lost: after 90 s the ESP32 opens "PC-Waker Setup" and keeps trying your network. After 5 minutes without Wi-Fi it restarts, unless someone is connected to the setup network. This repeats until Wi-Fi returns.
- No WoL: check BIOS and OS settings, or use smart wake.
- Wrong status: disconnect PLED− and recheck your voltages.
- Power cut: the PC stays off if "Restore on AC power loss" is disabled.

## License
MIT, see `LICENSE`. Third-party components keep their own licenses. ESPHome's C++ code is GPLv3, which matters if you share compiled firmware.