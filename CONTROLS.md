# hello-smk37: the controls

**[Türkçe](CONTROLS.tr.md)** · [README](README.md)

Every control shows on the screen the moment it moves. What each one does, and the `plat.h` call that reads it:

| Control | Does | Read with |
|---|---|---|
| 37 keys (C3–C6) | play one voice (the last key wins), velocity sets the level; USB MIDI note on / off, channel 1 | `plat_smk_key_edges`, `plat_smk_keys`, `plat_key_vel` |
| K1 | MASTER in dB, −60 … 0 dB and OFF; slow turns 0.5 dB, fast turns 3 dB; stops at 0 dB | `plat_smk_enc(0)` → `plat_master_set` |
| K2 (bank A) | WAVE: sine / triangle | `plat_smk_enc(1)` |
| K3–K8, K2 in bank B | counters, one set per KNOB BANK | `plat_smk_enc(2..7)` |
| KNOB BANK | bank A / B (lit: B) | `plat_smk_button_edges` |
| faders 1–4 | values per FADER BANK; A1 = voice LEVEL. After a bank change a fader takes over only when it reaches its stored value ("MOVE TO PICK UP") | `plat_smk_fader` |
| FADER BANK | bank A / B (lit: B) | `plat_smk_button_edges` |
| 16 pads | velocity (shown on the pad), a colour each, bright while held; USB MIDI notes 36–51, channel 10 | `plat_smk_pad_edges`, `plat_smk_pads`, `plat_smk_pad_vel`, `plat_smk_pad_rgb` |
| SCALE + pad | latch the pad (stays lit) | |
| pitch wheel | ±2 semitones | `plat_smk_bend` |
| mod wheel | vibrato (6 Hz, up to ½ semitone) | `plat_smk_mod` |
| OCT− / OCT+ | octave −2 … +2 | `plat_smk_button_edges` |
| REC | save the settings (octave, wave, MASTER). Lit while something is unsaved | `plat_store_save` |
| every other button | shows its name; lit while held | `plat_smk_buttons`, `plat_smk_leds` |

MIDI in is read and dropped (fm1-base's template shows how to play it).

## Power-on keys (from the board layer, not this app)

| Held at power-on | |
|---|---|
| REC | the chip's update mode (UBOOT): for a flash backup or recovery (in the layer's code; not yet tried on a unit) |
| OCTAVE− + OCTAVE+ | the button setup (panel calibration) |

## The screen

From the top: the name and MASTER (or a message for a moment) · the 18 buttons · K1–K8 and their values, the KNOB
BANK letter · the 4 faders (a white mark where a fader is that has not picked its value up yet), the pitch and mod
wheels · the 16 pads · the 37 keys, the octave, the playing key's velocity, "REC: SAVE" while unsaved.
