# Fingerprint readers

Android asks a service for fingerprints (`android.hardware.biometrics.fingerprint`), and phones bring one for their own reader. This is
one for computers: it stands on [libfprint](https://fprint.freedesktop.org), which has the drivers for the readers that laptops,
keyboards and USB sticks have.

| File | What |
|---|---|
| `service.cpp` | The service: enroll, compare, remove, and an end after five wrong fingers |
| `drivers.c` | Whether one of the drivers knows a USB device that is there |
| `aidl/` | Android's interface, version 5, as Android 17 has it |
| `meson.build`, `subprojects/` | libfprint and the libraries that it needs, each at one commit, as one program without anything beside it |
| `etc/` | What starts it, and what tells the system that there is a reader |

`scripts/image/fingerprint.sh` of the main repository builds it with the NDK.

## How it works

Most computers have no reader, and nothing of this may show there. So `service --look` runs at every start, before the system does. It
compares the USB devices with the drivers' lists and opens none. When it finds one it sets two properties:

- `ro.boot.product.vendor.sku=fingerprint`: Android reads `etc/permissions/sku_fingerprint` as well, and has the feature
  `android.hardware.fingerprint`. Settings, the lock screen and apps offer fingerprints from then on.
- `ro.vendor.barq.fingerprint`, the reader's name, which starts the service.

A reader in a USB port that is plugged in later is found at the next start of the computer.

- **Where fingerprints are:** many readers keep them in their own memory and compare by themselves. For the others, the template that
  libfprint makes is in `/data/vendor_de/USER/fpdata/barq`, which only root reads and which goes away with its user. A picture of the
  finger is never stored.
- **Another system on the same computer:** when the reader's memory is full, only what an earlier Barq OS left in it goes.
- **How far it is trusted:** as `WEAK`, Android's class 2. It opens the lock screen and answers apps that ask who is there. Apps that want
  class 3, as banks do, ask for the password: they want a chip that vouches for the reader, and a computer's reader has none that Android
  could ask. After a start of the computer the password comes first, as on phones, since it opens the person's files. After five wrong
  fingers it is asked for as well.

## Which readers

The 259 USB devices in the lists of libfprint 1.94.100: many of Goodix, Synaptics, ELAN, FocalTech, EgisTec, FPC and Realtek, and older ones
of AuthenTec, UPEK, Validity and DigitalPersona. Its [list](https://fprint.freedesktop.org/supported-devices.html) has their numbers.

Not among them, because nobody has published a finished driver: Validity's and Synaptics' readers with the numbers `138a:0090`, `138a:0097`,
`138a:00ab`, `06cb:009a`, `06cb:00b7` and `06cb:00cb` (ThinkPads of about 2016 to 2018, HP's EliteBook G5 and G6), Broadcom's in Dell's Latitude, some of
Goodix, and readers that are not on USB.

## Tests

`fingerprint.sh … all` builds it with libfprint's readers that need no hardware. With `setenv FP_VIRTUAL_DEVICE_STORAGE /data/local/tmp/fp.sock`
in both services of `etc/fingerprint-barq.rc` such a reader is there, and takes its fingers from that socket:

```sh
printf 'SCAN right-index' | nc -U /data/local/tmp/fp.sock     # this finger touches it
printf 'RETRY 1' | nc -U /data/local/tmp/fp.sock              # a touch that was too short
```
