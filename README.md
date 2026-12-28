# device/barq/barq_x86_64

The [Barq OS](https://github.com/ZiadAliGamal/barq-os) product for Intel and AMD PCs, and our changes to the projects it is built
from. Everything about hardware comes from the base's `device/pc/pc_x86_64`, which this product inherits.

```sh
source build/envsetup.sh && lunch lineage_barq_x86_64-cp2a-userdebug && m systemimage
```

| Path | What |
|---|---|
| `barq_x86_64.mk` | The product: name, brand, defaults |
| `patches/`, `apply_barq_patches.sh` | [Our changes](patches/README.md) to projects we do not fork. Run the script after every sync |
| `kernel/` | Kernel patches and options of ours, added to the base's when the script runs |
| `grub/` | The theme of the startup menu |
| `fingerprint/` | [Fingerprint readers](fingerprint/README.md): the service that Android asks, with the drivers |
| `bridge/` | [ARM apps](bridge/README.md): which translator goes in, if any |

The build only takes product names that start with `lineage_`. The device stays `pc_x86_64`: the board file, the output folder and
the ISO tools go by that name. On a computer's disks everything carries our name: the folder `/barq`, `EFI/BarqOS` on the EFI
partition, `BarqOS` on a USB stick that keeps its data.

SELinux runs permissive: it logs what it would stop, and does not stop it.
