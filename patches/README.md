# Patches

Our changes to projects we do not fork. `apply_barq_patches.sh` applies them with `git am` after every
`repo sync`, after the base's own `device/pc/pc_x86_64/patches/apply.sh`.

```
patches/<project path in the tree>/NNNN-title.patch     any project, git format-patch output
kernel/patches/NNNN-title.patch                          the kernel (kernel/pc, linux-stable 7.2)
kernel/config.d/name.config                              kernel options, one file per change
```

## What is here

| Project | Patch | Why |
|---|---|---|
| `device/pc/pc_x86_64` | 0001 | Barq OS in the live ISO's menu |
| | 0002 | The installed GRUB takes its theme from `grub/` |
| | 0003, 0004 | Boot log and first start screen in Barq's colors, with the B |
| | 0005 | The same on the update screen |
| | 0006, 0014 | Barq OS in the Secure Boot help, in English and Arabic, the key's name and GRUB's SBAT line |
| | 0007 | Arabic on the first start and update screens, with the bar from right to left |
| | 0008 | The kernel's crash screen: the B, our colors, our address |
| | 0009 | The drive is called `BARQ_OS` |
| | 0010 | Older Broadcom Wi-Fi cards get an open driver, since the closed one is not in the image |
| | 0011 | The folders on the disks carry our name, so Barq OS can sit beside another system of the same base |
| | 0012, 0015 | The kernel and the drivers say that they are Barq OS' |
| | 0013 | Firmware that has to be fetched comes from its maker or a public collection, not from a private server |
| | 0016 | ARM apps start: a setting meant for another translator stopped all of them |
| | 0017 | Files that the ISO has twice are on the medium once |
| | 0018 | Two parts of the kernel for the programs in containers: how Windows programs wait for each other, and memory that a program shares with the graphics chip |
| `frameworks/base` | 0001 | The bar's popups open under their button in Arabic too; they opened on the other side |
| | 0002, 0011 | The phone panel leads to our phone app, and knows the computer's side under our name |
| | 0003 | The desktop bar's own colors: slate and sky instead of lavender |
| | 0004 | The wallpaper's colors stay after a restart |
| | 0005 | A light window's title bar keeps its dark buttons in the dark theme |
| | 0006 | Overlays are no apps: they fill no list of apps any more |
| | 0007 | The system's own dialogs are right to left in Arabic, Hebrew and Persian |
| | 0008 | An app does not lose the network for good because the system looked at it in the middle of an update |
| | 0009 | Meta+Space and left Alt+Shift change the language, as on other computers |
| | 0010 | A damaged file about the use of apps does not make the computer start again and again |
| | 0012 | The tool for screenshots no longer shows up in its own pictures on slow computers |
| | 0013 | The open programs stay in the taskbar while a slow computer opens another |
| | 0014 | The date in the bar changes with the language, also on a busy computer |
| | 0015 | The battery's statistics find the processor in languages with numerals of their own |
| | 0016 | New notifications come from the left in a language from right to left |
| | 0017 | The list of notifications opens in its panel in a language from right to left; it was on the other side for a moment |
| | 0018, 0019 | A window that draws its own title bar follows the pointer smoothly and goes over the edge of the screen |
| `frameworks/libs/systemui` | 0001 | One family of color for the usual styles, which add purple beside any blue |
| | 0002 | The day on the calendar's icon in the numerals of the system |
| `packages/apps/Launcher3` | 0001 | The switch of Barq Connect under its own name |
| | 0002 | A Linux or Windows program's window has its own icon in the taskbar from the first moment |
| | 0003 | The icon of a Linux or Windows program has no second, small one on it |
| | 0004 | The taskbar minimizes the windows of apps that start in the background with the computer |
| | 0005 | The icons and widgets of the desktop begin at the right in a language from right to left |
| | 0006 | The first pinned app of the taskbar is beside the Start button there too |
| | 0007 | The names under the desktop's icons change with the language, also on a busy computer |
| `packages/apps/Settings` | 0001 | The Bluetooth page finds headphones, keyboards and phones on older Intel chips |
| | 0002 | A search among the languages that comes too early does not close the page |
| | 0003 | One's own private DNS name is not replaced by a provider's |
| | 0004 | The page about the battery opens with batteries that report nonsense |
| | 0005 | The tab for private apps opens without a work profile |
| | 0006 | Barq Connect is found under its own name |
| | 0007 | The text while the desktop starts can be read in the light theme too |
| `packages/apps/SettingsIntelligence` | 0001 | The search in Settings survives an app that does not answer |
| `packages/apps/SetupWizard` | 0001, 0004 | No statistics: they would go to the makers of the base |
| | 0002 | The system keeps its colors when the setup ends; no purple among the choices |
| | 0003 | Arabic and English first in the list of languages, and both names of each, so that a search finds it |
| | 0005 | A live session on a slow computer starts on the desktop, not in the setup |
| | 0006 | Right to left in Arabic, Hebrew and Persian |
| | 0007 | The languages above the chosen one are not hidden when the list opens |
| | 0008 | The language brings the time zone, and the word for the owner |
| | 0009 | Our name in the scripts |
| | 0010 | The online location service, which sends the Wi-Fi networks around to a company, is off until one turns it on |
| | 0011 | The page about Google Play leads to our App center, which gets it from Google |
| | 0012 | A language stays the chosen one with either kind of numerals |
| `packages/apps/LineageParts` | 0001 | What counted and sent statistics is taken out |
| | 0002 | Three taps on the version show our own page |
| | 0003 | The page about the people behind the base is gone; [licenses](https://github.com/ZiadAliGamal/barq-os/blob/main/docs/licenses.md) names the projects |
| | 0004 | No heading without anything under it on the page about security |
| `packages/apps/PcFiles` | 0001 | Teal where the app has purple in its code |
| | 0002, 0003 | A double click on `.exe`, `.msi`, `.deb`, `.dmg` and `.pkg` files opens them in the App center |
| `packages/apps/PcDisks` | 0001 | Files can be copied to partitions and memory cards that were formatted as root |
| `packages/apps/PcLogin` | 0001 | No empty panes stay on the sign-in screen when an account is chosen |
| `packages/apps/PcWayland` | 0001 | GTK 4 programs of the Linux part show their window |
| | 0002 | Linux apps learn our desktop's name (with `packages/apps/PcTerminal` 0001) |
| | 0003 | Windows of X11 and Windows programs show in a virtual machine too |
| | 0004 | Installers for Windows have a picture in the title bar and the taskbar |
| | 0005 | The title bar of a Linux or Windows program is light or dark like all others; it was always dark |
| | 0006 | Windows and Mac programs get to know the dark theme, the color, the scale and the numerals of the system |
| | 0007 | A window that draws its own title bar, as browsers do, moves like all others: also when it is maximized or as wide as the screen |
| | 0008 | A Windows program that asks for the focus and has it changes nothing; the whole desktop was arranged anew each time |
| | 0009 | Programs get the whole way of a mouse that reports often, not a part of it; a scroll bar goes on to follow outside of its window |
| | 0010 | The side buttons of a mouse and the keyboard's key for a menu reach Windows, Mac and Linux programs |
| | 0011 | A program that changes its title all the time does not hold up the mouse and the keys of the others |
| | 0012 | Windows are not laid out anew when a screen has not changed |
| | 0013 | The process that all windows of Windows, Mac and Linux programs need is not among the first to go when the memory gets short; its sound comes first |
| `packages/apps/PcTerminal` | 0002 | Windows programs wait for each other inside the kernel, some twenty times as fast, and Mac programs share their pictures with the graphics chip (with device 0018) |
| | 0003 | The server that shows the pictures of Windows and X11 programs comes before a program that keeps every core busy |
| | 0004 | Two programs that open at the same time find each other: each could start the Windows part for itself, and wait for the other for good |
| | 0005 | A program that takes all of the memory is ended itself, and not everything else before it |
| | 0006 | Programs and games see a game controller that is plugged in while they are open |
| `packages/apps/PcTaskManager` | 0001 | The system's own programs under our name |
| | 0002 | The details show the names on a small screen too |
| `packages/apps/PcTextEditor` | 0001 | Teal and blue where the app has purple in its code |
| `packages/apps/PcDiagnostics` | 0001 | The same |
| | 0002 | The test of names looks up the site of our own page |
| | 0003 | Saved logs have our name |
| `packages/apps/PcPrint` | 0001, 0002 | Printers, and Android, get to know the print service by our name |
| `packages/apps/PcInstaller` | 0001, 0006 | Barq OS in the startup menu and the firmware's boot list |
| | 0002 | System updates reads the list that comes with our newest release. The base's own would replace Barq OS with another system |
| | 0003 | The folders on the disks carry our name (device 0011) |
| | 0004 | No offer of Google apps that cannot be downloaded |
| | 0005 | The text on a chosen tile can be read |
| | 0007 | It takes add-ons that are EROFS images, as the App center makes them |
| | 0008 | The welcome tour has our name and colors, and leads to our page for reports |
| | 0009 | The system carries the certificate of who built it, so an install made by hand takes updates too |
| | 0010 | The download of an update goes on by itself when the connection breaks |
| | 0011 | No word about editions: there is one |
| | 0012 | Only what changed since the installed version is downloaded, when the release has that. The service puts the new system together beside the old one and checks all of it |
| `packages/providers/DownloadProvider` | 0001 | A tap on a downloaded app in Downloads opens the installer |
| `packages/apps/{Etar,Profiles,CertInstaller,KeyChain}`, `packages/screensavers/PhotoTable`, `packages/services/DeviceAsWebcam` | 0001 | Right to left in Arabic, Hebrew and Persian |
| `packages/apps/Etar` | 0002 | The calendar's month stands above the days, not over one of them |
| `packages/apps/BarqConnect`, the computer's side of Barq Connect | 0001 | The QR code leads to our phone app |
| | 0002 | The phone as touchpad and keyboard of the PC. Off until the user of the PC turns it on |
| | 0003 | Arabic for the texts of 0002 and the rest of the app |
| | 0004 | What the phone sends goes to `Downloads/Barq Connect` |
| | 0005 | A package of its own, so it is no other app's update |
| | 0006 | The phone's Win key opens the start menu |
| | 0007 | The phone app learns which language the PC speaks, and offers it |
| | 0008 | It is in the start menu |

Arabic for every other app, icons, names and colors that are resources need no patch: they are overlays in
`barq_vendor_pc_ui/overlay`. `scripts/image` of the main repository makes the changes in code inside a finished image.

## Adding a fix

1. Reproduce it, and keep the log: **Diagnostics** exports it, or `adb logcat -b all -d` and `adb shell dmesg`.
2. Check whether the base has fixed it since our pins: `barq_manifest/update_pins.py --check` lists what is new. If so, move them.
3. Fix it in the project's folder and commit: what goes wrong, on which PC, why this change is right.
4. `git format-patch -1 -o device/barq/barq_x86_64/patches/<project path>`, numbered after the last one there.
