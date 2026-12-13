# Echo Dot 4th gen with Clock (ganache)

Status: **builds, not yet run on hardware.**  No ganache has been rooted or booted with this port yet; every claim
below comes from a REA (reverse-engineering) diff of the stock firmware (`alexa-rea/ganache-port/`, build NS6575/8349,
the same build brownie is pinned to), not from a running device.  Treat every field in `board.c` marked
NEEDS-HARDWARE as brownie's stand-in value until someone measures it on a real ganache.

## Why this is brownie's platform

ganache is the Echo Dot 4 *with Clock* (model AEOGN; MODELS.md lists B7W644, the box's print — getprop
`ro.product.model` on the firmware itself reads AEOGN).  A REA diff of ganache's system.img against brownie's (both
8349) found ganache's userspace to be brownie's **plus 14 files, all for the LED-clock stack**: `displayd`,
`init.displayd.rc`, `libdisplay_hal.so`, `libAPLRuntimeInterface.so`, brightness libs, `LEDSegmentConfig.json`,
`led_display_config.json`, `DisplayConfig.json`, `DisplayPriorityConfig.json`, `locale_to_led_hello_message_map.json`.
No file exists only in brownie.  Every shared stock library (`libmixerAPI.so`, `libpryon.so`, `libasp.so`,
`AlexaHybridExecutionControllerLitespeed`) is byte-identical apart from the GNU build-id; the boot chain (U-Boot
2019.04, the same `lk`/preloader) is the same version, board/device-tree aside.

## The LED ring and the mute indicator: confirmed, not a new mechanism

The 12-LED RGB ring, the volume/action buttons and the mute latch are **not part of the clock-only addition** —
they are ganache's copy of brownie's exact same hardware, confirmed by a field-by-field diff of ganache's own
boot.img device tree (`fdt-emmc_hvt`, `fdt-nand_dvt`, `fdt-nand_mp`) against brownie's:

- `gpio-keys`: `volumeup`/`volumedown`/`action`, the same GPIO numbers as brownie's.
- `gpio-privacy`: the mute latch (`state_event`, gpios `0xd 0xd`) and the mute button (`button_event`, gpios
  `0xd 0x2b`), the same GPIO numbers as brownie's.  **There is no separate GPIO LED node anywhere in ganache's
  device tree beyond the 12-LED ring** — the red "mute" indication a person sees at the mute button is the ring
  itself (stock's `volume-muted.animation` / `volume_mute-active.animation` / `volume_mute-ready.animation`,
  present in ganache's `system.img` under the same names as brownie's), not a dedicated LED inside the button.
- The ring itself: `lp5036@31` / `is31fl3246@31` / `aw21036@36` on `i2c@11007000`, the same `ti,led-module` /
  `rgb-map` mapping, the same `led_mute_ring_config_1.json` / `_2.json` format, the same `ledcontroller` and
  `libacehal_led.so` binaries as brownie's.

The mute indication is driven entirely by the stock `gpio-privacy` kernel latch + the stock, untouched
`ledcontroller` daemon — **hassmic never has to do anything for it to work**, on brownie or on ganache, because
hassmic never stops `ledcontroller` or touches the privacy latch driver (`device.conf`: neither is an
`ALEXA_SERVICE`).  The same is true of `displayd` (the clock face + LED-segment digits, a separate HAL,
`libdisplay_hal.so`, unrelated to the RGB ring): it is left running, untouched, so the clock keeps working.

hassmic's own ring (`ring.c`, 588 patterns, listening/thinking/speaking/etc.) uses the **text-animation mechanism
already proven on brownie** (`device.mk`: "`ring.c` makes ours in that format, so none of cannoli's binary ones and
no libhmled.so shim") — not the SCP/ACE-LED-Manager IPC that the Echo Dot 5's `ledshim.c` (`src/ledshim/ledshim.c`)
works around.  Since ganache ships the identical `ledcontroller` + `led-resources/*.animation` format + ring device
tree as brownie, this mechanism is expected to carry over unmodified; this has **not been confirmed on hardware**.

## What is still unverified / needs a real ganache

- Everything in `board.c` marked NEEDS-HARDWARE: which speaker amplifier a given unit has (TAS5805M vs MAX98396),
  the volume curve (`devices/README.md` "Volume curve"; stands in with `board_vol_dot2` until measured, like every
  other unmeasured model), the light sensor i2c path, `call_mic`, `music_latency_ms`.
- Whether hassmic's ring text-animation install actually plays correctly through ganache's `ledcontroller` the way
  it does on brownie's (same binary name, not yet proven identical byte for byte or run side by side).
- The physical USB test pads for firebreak's BROM unlock (brownie: GND=TM92, D-=TM49, D+=TM48; unknown on the clock
  board until opened — `alexa-rea/ganache-port/device-ganache.conf`).
- The actual root + boot + install run on a real device (the whole `scripts/setup.sh` flow), which firebreak's
  MT8512 BootROM unlock route is expected to support without device-specific addresses
  (`alexa-rea/ganache-port` firebreak driver notes), but which has not been executed on hardware.

See `alexa-rea/ganache-port/` (a separate, non-public repo on the same machine) for the full firmware analysis this
device profile is built from: `README.md`, `PORT_STATUS.md`, `patch_derivation.md` (the U-Boot root patch, ported
from brownie/firebreak and round-trip verified), and the published TWRP recovery build.
