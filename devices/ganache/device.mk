# Echo Dot 4th gen with Clock (ganache), Fire OS NS6575 / 8349: same SoC, kernel, mixer, Pryon and NDK target as
# brownie's — REA diff (alexa-rea/ganache-port) found ganache's userspace to be brownie's + 14 LED-clock-only files
# (displayd, libdisplay_hal.so, LEDSegmentConfig.json, ...); every shared binary (AlexaHybridExecutionControllerLitespeed,
# audio HAL, libmixerAPI.so, libpryon.so) is byte-identical apart from the GNU build-id.
TARGET := armv7a-linux-androideabi24
AUDIO := src/hassmic/audio_mixer.c
WAKE := src/hassmic/wake_pryon.c
LIBS := libmixerAPI.so libpryon.so libopus.so libz.so
# The ring is ledcontroller's, text animations like brownie's (/system/etc/led-resources/*.animation): ring.c makes
# ours in that format, so none of cannoli's binary ones and no libhmled.so shim.  Confirmed from ganache's own
# system.img and boot.img device tree (devices/ganache/README.md): same ledcontroller binary name, same
# led_mute_ring_config_1/2.json format, same lp5036/is31fl3246/aw21036 ring nodes and gpio-privacy mute latch as
# brownie's, so the same mechanism applies unmodified.
KMOD    := hassmic_rcpi4m
KCFLAGS := -DHM_KALLSYMS
KVER    := 4.9.77
KSRC_URL    := https://cdn.kernel.org/pub/linux/kernel/v4.x/linux-4.9.77.tar.xz
KSRC_SHA256 := 7c29bc3fb96f1e23d98f664e786dddd53a1599f56431b9b7fdfba402a4b3705c
KCONFIG := devices/ganache/kconfig
