/* Echo Dot 4th gen with Clock (ganache), Fire OS NS6575 / 8349.  Worked out from the firmware (alexa-rea/ganache-port):
 * a REA diff of ganache's boot.img FIT/device-tree and system.img squashfs against brownie's (devices/brownie/board.c),
 * both on the same NS6575/8349 build.  NOT YET RUN ON HARDWARE: nothing below has been rooted or booted on a real
 * ganache (brownie's board.c was confirmed on a real Dot 4; this file is confirmed only by byte-for-byte comparison
 * of firmware images, listed field by field below).  Anything that on brownie came from measuring a running Echo
 * is marked NEEDS-HARDWARE here and stands in with brownie's value until measured on a ganache.
 *
 * Confirmed identical to brownie by DTB diff (devices/ganache/README.md): gpio-keys (volumeup/volumedown/action,
 * same GPIO numbers), gpio-privacy (mute latch + mute button, same GPIO numbers: state gpios 0xd 0xd, button gpios
 * 0xd 0x2b), the 12-LED ring (lp5036@31 / is31fl3246@31 / aw21036@36, same ti,led-module mapping, same rgb-map,
 * same led_mute_ring_config_1/2.json and *.animation resource names) and the ledcontroller binary itself.  There is
 * no separate GPIO LED node anywhere in ganache's device tree beyond the 12-LED ring: the "mute" indication (ring
 * solid red) is the ring itself playing volume-muted.animation under the stock gpio-privacy latch + ledcontroller,
 * entirely independent of the Alexa client and of hassmic — the same mechanism already in effect, unmodified, on
 * brownie, and never disabled by this port (device.conf: displayd and ledcontroller are not ALEXA_SERVICES, so
 * hassmic never stops them). */
#include "board.h"
#include <stddef.h>

/* NEEDS-HARDWARE: brownie's board.c found both a TAS5805M and (on another unit) a MAX98396 amplifier across
 * different brownie boards; which one a given ganache unit has is unknown until opened.  Standing in with brownie's
 * TAS5805M table until measured on a ganache (speaker_gain / speaker_gain_alt below do the same for the MAX98396 case). */
static const struct board_gain speaker_gains[] = {
    { "Master TAS5805m Playback Volume A", 110, 2, 0, 0, 118 },
    { NULL, 0, 0, 0, 0, 0 },
};

const struct board board = {
    .model = "Echo Dot 4 with Clock (ganache)",
    .project = "hassmic.echo-dot-4-clock",
    .product = "Echo Dot 4 with Clock (hassmic)",
    .default_name = "Echo Dot 4 Clock",
    .codename = "ganache",

    /* gpio-keys: volumeup KEY_VOLUMEUP, volumedown KEY_VOLUMEDOWN, action KEY_HELP — confirmed byte-identical to
     * brownie's in ganache's own boot.img device tree (fdt-emmc_hvt, fdt-nand_dvt, fdt-nand_mp all agree). */
    .keypad = "name:gpio-keys",
    /* gpio-privacy: the latch ("gpio-privacy-state", SW_MUTE_DEVICE) and the button ("gpio-privacy-button",
     * KEY_MUTE) — confirmed byte-identical GPIO numbers to brownie's (state gpios 0xd 0xd, button gpios 0xd 0x2b,
     * enable-gpio-toggle-duration 50 ms) in ganache's device tree. */
    .privacy_input = "name:gpio-privacy-state",
    .privacy_state = "/sys/devices/platform/gpio-privacy/state",
    .privacy_latch = 1,
    .bt_dev = "/dev/stpbt",                             /* same btmtksdio as brownie's: WiFi/BT confirmed functionally identical */
    .bt_service = "btmanagerd",
    .bt_mac = "/proc/idme/bt_mac_addr",
    .wake_id = "alexa",
    .wake_manifest = "/system/local/models/keyword/en-US/ALEXA/pryon.manifest",
    .earcon_dir = "/system/local/share/earcon/base/",
    .thermal_type = "mtktscpu",
    /* NEEDS-HARDWARE: brownie's light sensor path was read back on a running Dot 4; ganache's device tree was not
     * checked for its TSL2572 i2c path specifically (expected the same i2c-ipi bus as brownie's: not yet confirmed). */
    .light_sensor = { "/sys/bus/i2c/devices/2-0039/iio:device1/calibrated_lux",
                      "/sys/bus/i2c/devices/2-0039/iio:device0/calibrated_lux" },
    .volume_steps = 30,
    /* 12 LEDs on one of three drivers (lp5036@31, is31fl3246@31 or aw21036@36 on i2c@11007000, ledmod_0..11):
     * confirmed present in ganache's device tree with the same ti,led-module / rgb-map mapping as brownie's (the
     * MP config tree lists all three, exactly as brownie's MP does; DVT/emmc_hvt list lp5036 only, same as a
     * brownie unit that has that chip).  libacehal_led.so (findLedDrvName) is present in ganache's system.img and
     * is NOT the same component as libdisplay_hal.so (the clock-only segment display HAL): the ring and the clock
     * face are driven by two separate HALs on ganache, and only the ring one (libacehal_led.so) matters for
     * hassmic's ring.c. */
    .ring_led_color = "/sys/class/leds/%s:ledmod_%d/color",
    .ring_led_chips = (const char *const[]){ "lp5036", "is31fl3246", "aw21036", NULL },
    /* NEEDS-HARDWARE: volume curve must be measured on a real ganache (devices/README.md "Volume curve"); every
     * other unmeasured model stands in with board_vol_dot2 (`make unit-volcurve` prints `todo` for it until
     * replaced) — PLAN.md records this as missing. */
    .volume_curve = board_vol_dot2,
    /* NEEDS-HARDWARE: which amplifier (TAS5805M or MAX98396) a given ganache unit has is unknown until opened;
     * standing in with brownie's TAS5805M values and brownie's MAX98396 fallback path. */
    .speaker_gain = "Speaker Volume A",
    .speaker_gain_stock = 11,
    .speaker_gain_limit = 17,
    .speaker_gain_alt = speaker_gains,
    /* NEEDS-HARDWARE: not measured; standing in with brownie's (same SoC/AFE.cfg "Voice" path expected: audio HAL
     * confirmed functionally identical to brownie's in the REA diff). */
    .call_mic = 1,
    .sco = SCO_PCM, .sco_play = "DL6 Playback", .sco_cap = "UL5 Capture", .sco_play_ch = 1, .sco_cap_ch = 2,
    .sco_msbc_chip = 1,
    .sco_route = (const char *const[]){ "O00 I00 Switch", "O01 I01 Switch", "O02 I02 Switch", "O03 I03 Switch", NULL },
    /* NEEDS-HARDWARE: Sendspin's output latency must be measured on a real ganache (docs/sendspin-latency.md);
     * standing in with brownie's 47 ms until then. */
    .music_latency_ms = 47,
};
