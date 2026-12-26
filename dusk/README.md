# SP-1 Dusk | Keys and layouts

**Copilot:** Keyboard mode → Profile 2 → Layer 1.

**Mac:** Keyboard 3 → L1 ChatGPT / Codex. Keyboard 4 → L1 Claude Code CLI or L2 Claude desktop.

**JIANT:** MIDI mode → Profile 1.

**Teams:** Keyboard 2 → L5. **Windows dictation:** Keyboard 2 → L2 or L6.

`Fn` = the **•• Power** button. `Rec` = the **Rec/Play** button. T1–T4 are the four Track buttons in order. Each mode has its own eight profiles, each with eight layers. Switching profiles does not switch modes.

## Getting around

Hold **Fn first**, tap the second button, then release Fn. Profiles and layers wrap from 8 to 1 and back.

| Gesture | Result |
|---|---|
| Fn + T4 | Switch Keyboard / MIDI. Watch the side LEDs: middle pair = Keyboard, outer pair = MIDI. |
| Fn + Volume + / − | Next / previous profile in this mode |
| Fn + Forward / Back | Next / previous layer in this profile |
| Fn + Rec | Toggle Bluetooth on release. Pair with `feldd`. |
| Fn + T1 | Show battery gauge while held. See battery caveat below. |
| Fn + T2 | Switch LED brightness between dim and full |
| Fn + T3 | MIDI panic: sound off, reset controllers and notes off on all 16 channels |
| Fn alone, short tap | **Enter on every Keyboard profile and layer.** Sends to the focused app, including confirmation dialogs. No Enter in MIDI mode. |
| T4 alone in Keyboard mode | Tap to open the app switcher. Navigate with faders 1–2 or the rocker. Tap T4 again to select. |
| Fn alone, hold about 5 seconds | Power off |
| T1 + T4, hold about 1.2 seconds | **Firmware update mode (DFU).** Avoid this chord during normal use. Also works when reconnecting USB. |

**Check your profile:** Hold Fn for about a second, then release. The front row shows the profile. Avoid a quick tap when checking: a 40–300 ms tap sends Enter in Keyboard mode.

**App switching:** Tap T4 to send Tab once and keep Alt (KB 1, 2, 5–8) or Command (KB 3–4) down. The T4 LED stays lit. Forward or Volume + moves right; Back or Volume − moves left. Tap T4 again to release the modifier and select. The profile determines the modifier, not the connected computer. USB takes priority over Bluetooth for app switching, faders and Enter. T4 overrides the saved keyboard mapping, including Next Song. MIDI T4 is unchanged. For mode switching, press Fn **before** T4.

### Faders on every keyboard layer

| Fader | Action | When |
|---|---|---|
| 1 | Left arrow once per 10% travel in either direction | All keyboard layers, including the switcher |
| 2 | Right arrow once per 10% travel in either direction | All keyboard layers, including the switcher |
| 3 | Brightness down / up: Ctrl+Alt+Shift+F1 / F2 | Switcher closed |
| 4 | Volume down / up: Ctrl+Alt+Shift+F8 / F9 | Switcher closed |

Faders 1 and 2 send plain arrow keys without T4. With the app switcher open, they navigate apps instead. No host bindings are needed for arrows.

Faders 3 and 4 use relative shortcuts, not native display or sound reports. Bind the keys on the host; on Mac, Alt means Option. The existing Windows SP1Media tray utility handles volume only among these four shortcuts. A full stroke sends 20 brightness or 50 volume taps on Windows profiles, 16 of either on Mac profiles. Allow taps to finish before reversing. The actual effect depends on the host's step size. Keyboard mode no longer sends MIDI fader CCs. MIDI mode retains its own mappings.

**Check your layer:** Look at the side row after any brief animation finishes.

| Number | Front row while holding Fn: profile | Side row at rest: layer |
|---|---|---|
| 1–4 | That many solid lights, starting at the left | One solid light at position 1–4 |
| 5–8 | All four lit, with position 1–4 blinking respectively | One blinking light at position 1–4 |

For example, **two solid front lights** while holding Fn means Profile 2. **First side light blinking** at rest means L5, not L1.

Bluetooth: a sweep from LED 1 to 4 means on; 4 to 1 means off. Two flashes mean BLE MIDI is ready, not necessarily that the keyboard is paired. Three rapid flashes mean Bluetooth is unavailable.

**Battery caveat:** The Bluetooth percentage is a demo counter cycling through 0–6, not actual charge. The side gauge can also show four solid lights when unplugged. Neither is a reliable charge check on this build.

## Keyboard 2 — Dusk Copilot

### L1: Copilot CLI

Focus Copilot CLI and run `/voice on`. Hold Rec while speaking into the computer's selected microphone. Release, review the text, then tap Fn to send. The SP-1 sends keys, not microphone audio.

| Control | Action | Key sent |
|---|---|---|
| Rec, held | Push to talk | Space, held |
| Volume + or Forward | Move up in a list | Up arrow |
| Volume − or Back | Move down in a list | Down arrow |
| T1 | Cancel / back | Esc |
| T2 | Clear from the cursor to the start of this line | Ctrl+U |
| T3 | Play / pause media | Ctrl+Alt+Shift+F5 |
| T4 | Switch apps | Alt+Tab |
| Fn, short tap alone | Confirm / submit | Enter |
| Faders 1–4 | Left arrow, right arrow, brightness and volume | See global keyboard faders above |

**Bad transcript?** At the end of a single-line prompt, press T2 and dictate again. For multiple lines, check what's left before pressing Enter. T2 does not clear the whole prompt.

### L2–L8: dictation, Teams and spare layers

| Layer | Rec | T1 | T2 | T3 | T4 | Volume + / − and Forward / Back |
|---|---|---|---|---|---|---|
| L2 & L6 — Windows dictation | Win+H | Esc | Play/pause | Previous | Alt+Tab | Volume up / down |
| L3 — custom shortcut | Ctrl+Alt+Shift+F10 | Esc | Play/pause | Previous | Alt+Tab | Volume up / down |
| L5 — Teams | Ctrl+Space | Ctrl+Shift+M | Play/pause | Previous | Alt+Tab | Volume up / down |
| L4, L7 & L8 | Unbound | Unbound | Unbound | Unbound | Alt+Tab | Unbound |

In Teams, hold Rec to temporarily unmute when that shortcut is enabled. T1 toggles mute. L2 and L6 are identical; Win+H opens Windows voice typing, not Copilot's hold-to-talk mode.

**Media helper:** On Windows, `SP1Media.exe` handles Ctrl+Alt+Shift plus F5 (play/pause), F6 (previous), F7 (next), F8 (volume down) or F9 (volume up). It does not handle L3's F10. These are shortcuts, not native media keys.

## Keyboard 1 — Editor pad

| Layer | Rec | T1 | T2 | T3 | T4 | Volume + | Volume − | Forward | Back |
|---|---|---|---|---|---|---|---|---|---|
| L1 | Unbound | J | K | L | Alt+Tab | O | B | GUI+S | GUI+Z |

GUI means Windows on Windows and Command on macOS. Letter keys are unshifted. Editor pad L2–L8 and **Keyboard profiles 5–8** have only the global T4, Enter, faders and Fn gestures.

## Keyboard 3 and 4 — Mac

Focus the app first. These layouts send shortcuts, not app commands. USB keyboard input takes priority over Bluetooth on these layers. Unplug USB from the PC when using Bluetooth with the Mac.

| Profile / layer | T3 session gesture | Choose |
|---|---|---|
| 3 L1 — Mac ChatGPT / Codex | Tap T3 for Control+Tab, then release | Rocker Up/Down, tap Fn to open. Some app versions cycle tabs directly. |
| 4 L1 — Mac Claude Code CLI | Tap T3 for Control+Down (App Exposé), then release | Rocker Up/Down, tap Fn to open. Exposé selects windows, not sessions within one terminal window. |
| 4 L2 — Mac Claude desktop | Hold T3 to send Control+Tab and keep Control down | Tap Forward or Volume + for next, Back or Volume − for previous. Release T3 to select. |

**Shared controls**

| Control | Action |
|---|---|
| Hold Rec | Handy local transcription: Control+Shift+D. Release to paste. |
| T1 | Escape |
| Tap T2 | Delete to start of line: Command+Backspace on desktop, Control+U in CLI. Not a full multiline clear. |
| Hold T2 about 1 second, then release | Type `/model` and Return. Use only in an **empty, focused prompt** that supports the command. Otherwise it can submit text. Assumes US-compatible slash and letter keys. |
| T4 | Command+Tab; tap to open, use rocker or faders 1–2, tap again to select |
| Tap Fn | Return: open, submit or confirm |
| Volume + / − or Forward / Back | Up / Down outside the held Claude desktop session gesture |

**Local voice setup:** Set Handy to Hold-only with Control+Shift+D, a local transcription model and auto-submit off. Disable any conflicting macOS Dictation shortcut. Leave Claude Code `/voice off`. Test first in TextEdit.

The firmware identifies these layouts by slot and name. Keep `Mac ChatGPT` and `Mac Claude AI` as the profile names.

Profile 3 L2–L8 and Profile 4 L3–L8 have only the global T4, Enter, faders and Fn gestures. If switching from Claude desktop to Codex, check the first side LED is solid (L1).

## MIDI 1 — JIANT Dusk

All controls use MIDI channel 1. **Rec toggles sustain (CC64)** on every layer. Forward and Back are unbound unless used with Fn. Changing layers does not send new fader values until you move a fader.

### Notes and chords

Middle C = C4 = MIDI 60. Hold a Track button to play its note or chord. The two Volume buttons also play notes on L2–L8.

| Layer | T1 | T2 | T3 | T4 | Volume + | Volume − |
|---|---|---|---|---|---|---|
| L1 | C4 | E4 | G4 | C5 | Toggle CC93 | Toggle CC92 |
| L2 | A2 G3 C4 B4 | F2 E3 A3 C4 | C3 G3 D4 E4 | G2 D3 G3 C4 | E5 | C5 |
| L3 | A2 | F2 | C2 | G2 | C3 | E2 |
| L4 | C4 | E4 | G4 | A4 | C5 | A3 |
| L5 | A4 | C5 | E5 | G5 | A5 | G4 |
| L6 | A3 | F3 | C3 | G3 | C4 | E3 |
| L7 | E4 | G4 | B4 | D5 | E5 | C4 |
| L8 | D2 F3 A3 C4 | F2 G3 A3 C4 | A2 E3 G3 C4 | G2 D3 A3 B3 | C5 | G4 |

### Faders

Each cell gives the MIDI CC number followed by its configured output range.

| Layer | Fader 1 | Fader 2 | Fader 3 | Fader 4 |
|---|---|---|---|---|
| L1 | CC74 (0–127) | CC71 (0–127) | CC94 (0–100) | CC91 (0–110) |
| L2 | CC102 (20–127) | CC73 (0–90) | CC72 (12–84) | CC91 (0–105) |
| L3 | CC102 (12–105) | CC103 (0–70) | CC104 (0–46) | CC5 (0–52) |
| L4 | CC74 (10–127) | CC75 (8–95) | CC72 (0–58) | CC94 (0–90) |
| L5 | CC73 (0–98) | CC75 (0–110) | CC105 (0–127) | CC72 (0–88) |
| L6 | CC18 (0–76) | CC17 (0–36) | CC102 (12–127) | CC1 (0–110) |
| L7 | CC93 (0–85) | CC94 (0–90) | CC91 (0–110) | CC10 (32–96) |
| L8 | CC102 (8–127) | CC1 (0–110) | CC91 (0–112) | CC7 (0–108) |

## Other MIDI profiles

Lists follow physical order: faders 1–4, Tracks 1–4, then **Volume +, Volume −, Forward, Back**. `M` = momentary CC, `T` = toggle CC, `N` = MIDI note number. Fader values are CC numbers. Zero is an assigned value, not a blank.

### MIDI 2 — OP-XY

The layer selects the channel: L1 = channel 1 through L8 = channel 8. The layout stays the same.

| Faders | Rec | Tracks | Volume +, Volume −, Forward, Back |
|---|---|---|---|
| 32, 33, 31, 38 | M104 | T9, M37, T29, M39 | M83, M84, M107, M105 |

### MIDI 3 — TX-6

Faders and Tracks use channels 1–4 respectively. Volume + and − use channels 5 and 6. Rec uses channel 7. Forward and Back are unbound.

| Layer | Faders | Rec | Tracks | Volume +, Volume − |
|---|---|---|---|---|
| L1 | 7, 7, 7, 7 | M46 | T120 on each | T120, T120 |
| L2–L4 | 0, 0, 0, 0 | M0 | T0 on each | T0, T0 |
| L5 | 80–83 | M0 | T80–83 | T80, T81 |
| L6 | 84–87 | M0 | T84–87 | T84, T85 |
| L7 | 88–91 | M0 | T88–91 | T88, T89 |
| L8 | 92–95 | M0 | T92–95 | T92, T93 |

### MIDI 4 — OP-1 field

All controls use channel 1.

| Layer | Faders | Rec | Tracks | Volume +, Volume −, Forward, Back |
|---|---|---|---|---|
| L1 | 46–49 | M105 | N60, N64, N67, N72 | T93, M64, M83, M104 |
| L2 | 50–53 | M0 | N0 on each | T0, M0, M0, M0 |
| L3–L4 | 0, 0, 0, 0 | M0 | N0 on each | T0, M0, M0, M0 |
| L5 | 112–115 | M0 | N112–115 | T112, M113, M114, M115 |
| L6 | 116–119 | M0 | N116–119 | T116, M117, M118, M119 |
| L7 | 120–123 | M0 | N120–123 | T120, M121, M122, M123 |
| L8 | 124–127 | M0 | N124–127 | T124, M125, M126, M127 |

### MIDI 5–8 — Default

Each layer uses the same four consecutive CC numbers three times: faders on channel 1, Tracks on channel 2, and Volume + / − / Forward / Back on channel 3. Buttons are momentary. Rec is unbound.

| Profile | L1 | L2 | L3 | L4 | L5 | L6 | L7 | L8 |
|---|---|---|---|---|---|---|---|---|
| 5 | 0–3 | 4–7 | 8–11 | 12–15 | 16–19 | 20–23 | 24–27 | 28–31 |
| 6 | 32–35 | 36–39 | 40–43 | 44–47 | 48–51 | 52–55 | 56–59 | 60–63 |
| 7 | 64–67 | 68–71 | 72–75 | 76–79 | 80–83 | 84–87 | 88–91 | 92–95 |
| 8 | 96–99 | 100–103 | 104–107 | 108–111 | 112–115 | 116–119 | 120–123 | 124–127 |

---

## Build and profile files

For an already provisioned Bluetooth module, add `-DEXTRA_CONF_FILE=link.conf -DEXTRA_DTC_OVERLAY_FILE=bt_link.overlay -DCONFIG_FELDD_BT_LINK_HID=y` to the firmware build's CMake arguments. This build does not provision or update the radio.

The [four profiles](profiles) are raw v9 protocol write payloads (`n` = zero-based global slot, `data` = base64), not the friendly JSON used by `sp1ctl.py set`. Back up existing slots before writing. MIDI 1 is slot 0; Keyboard 2, 3 and 4 are slots 9, 10 and 11. Firmware alone does not install these mappings.

The optional [Windows media helper](SP1Media.cs) can be built from a Visual Studio developer prompt with `csc /target:winexe /reference:System.Windows.Forms.dll /reference:System.Drawing.dll SP1Media.cs`. Run only one instance.
