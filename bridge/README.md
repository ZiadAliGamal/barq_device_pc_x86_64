# ARM apps

Barq OS runs x86_64 code natively. Apps that ship only ARM libraries need a translator, chosen at build time with `BARQ_ARM_BRIDGE`:

| Value | arm64 | 32-bit ARM | Can the ISO be shared? |
|---|---|---|---|
| `digitalis` (default) | [Digitalis](https://github.com/DigitalisX64/digitalis), open source (Apache-2.0) | no | yes |
| `none` | no | no | yes |
| `local` | Google's `libndk_translation` | Intel Houdini 14 | **no**, both are proprietary |

The published ISO (`scripts/image/build.sh` of the main repository) has Digitalis. Those of `local` can be added on an
installed computer: the App center gets them from Google's servers and GitHub when the person asks for it. An app that brings x86_64 or x86 libraries too keeps
using those: the translator only runs what has nothing else.

## `digitalis`

`setup_bridge.sh` downloads the bundle that Digitalis' makers build for Android 17 and publish with the exact sources of every part
(`SOURCES.json`), checks it, and puts it into `vendor/digitalis/prebuilts/`. `BARQ_DIGITALIS_DIR` picks a folder of your own instead, for
example one that you built with their scripts.

`berberis.mode` has to stay unset. The base set it to `heavy-optimize` for another translator, and with that value every ARM app ends at
the start; a patch for `device/pc/pc_x86_64` takes it out.

## `local`

`device/pc/pc_x86_64/device.mk` inherits `vendor/pc-ndk-local/ndk_translation.mk` when it exists. Its README, section "ARM apps",
describes the folder and where a builder's own copy of the files comes from. Keep the folder, and every image built with it, off GitHub
and other public hosts.

## Why the system itself is never translated

ART's native bridge works per app process. When Zygote forks `system_server` it passes no instruction set, and the runtime unloads the
bridge. So framework, SystemUI and the launcher have to be compiled for x86_64, which is why the interface of Barq OS is built from
source and not taken from an ARM phone.
