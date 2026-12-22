# Research: KolibriOS, MenuetOS and the Nintendo 3DS

## Short answer

KolibriOS and MenuetOS cannot run on a Nintendo 3DS and cannot be ported to it
in any practical way. Both are operating systems for **x86 / x86-64** CPUs,
written almost entirely in assembly (FASM). The 3DS has an **ARM11** CPU
(ARMv6K). The instruction sets are different, and neither system has an ARM
port. WinDS 95 therefore uses their **design ideas only** and is written from
scratch with the 3DS homebrew toolchain (devkitARM + libctru).

## The 3DS hardware (why x86 code does not fit)

| Part | Detail |
|---|---|
| CPU | ARM11 MPCore, 2 cores (applications get one), ARMv6K, VFPv2 floating point, 268 MHz (804 MHz on New 3DS with CFW clock) |
| RAM | 128 MB FCRAM (256 MB on New 3DS) |
| Video | PICA200 GPU, 6 MB VRAM |
| Screens | Top 800x240 (400x240 per eye), bottom 320x240 resistive touch screen |
| Storage | SD card, FAT32 |
| OS | Nintendo 3DS system software; homebrew runs as normal applications or through the Homebrew Launcher |

An x86 kernel cannot execute ARM instructions. A port would mean rewriting the
kernel, drivers, window manager and every application, not recompiling.

## KolibriOS

- Free and open source, **GPL-2.0**. Started in **2004** as a fork of
  MenuetOS. Written in **FASM assembly** for **x86 (i586 and newer)**.
- Very small kernel (well under 100 KB in its early versions), preemptive
  multitasking, own window manager with skins, taskbar with the **MENU**
  button, Docky and clock. Many small built-in applications (text editor,
  file manager, games, network tools). Boots from floppy, hard disk, CD, USB
  and in emulators such as QEMU.
- **ARM compatibility:** none. The code base is x86 assembly. Porting to ARM11
  would be a new operating system project, with no usable path for a 3DS
  homebrew app.
- Sources: <https://kolibrios.org/en/> and <https://en.wikipedia.org/wiki/KolibriOS>.

## MenuetOS

- MenuetOS is a small desktop OS written in **x86 / x86-64 assembly**. The
  32-bit version (Menuet32) is open source under the GPL; the 64-bit version
  (Menuet64) is proprietary. It has a graphical desktop, windows, networking
  and many built-in tools, and fits on a floppy disk.
- **ARM compatibility:** none. Forum posts mention only ideas or early plans
  for a Raspberry Pi version; there is no released ARM port, and nothing can
  run on the 3DS ARM11 CPU.
- Sources: <https://www.menuetos.net/> and <https://en.wikipedia.org/wiki/MenuetOS>.

## What WinDS 95 took from them

| Idea from KolibriOS / MenuetOS | In WinDS 95 |
|---|---|
| Taskbar with a main menu button and a clock | Taskbar with **Start** button, window buttons and clock at the right |
| Small window manager with a title bar and buttons | Draggable windows, minimize / maximize / close, z-order, up to 5 windows |
| Everything built in, no big runtime | One static C app, no libraries beyond libctru and libm |
| Very small footprint | About 0.3 MB installed (CIA); under 1 MB of RAM used for the frame buffers |
| Safe, simple built-in file tools | Read-only File Manager and Notepad; no delete or rename function |
| Desktop with icons and wallpaper | 4 wallpapers, 3 themes, 4 desktop icons that can be hidden |

No KolibriOS or MenuetOS source code is used in WinDS 95. Their licences and
CPU architecture do not fit this project.

## Open-source components that WinDS 95 really uses

| Component | Licence | Use |
|---|---|---|
| devkitARM (GCC, binutils, newlib) | GPL with toolchain exception | ARM11 cross compiler and linker |
| libctru | zlib | 3DS system access: graphics, touch, buttons, SD card |
| 3dstools (`3dsxtool`, `smdhtool`) | zlib / MIT | 3DSX and SMDH creation |
| makerom (Project_CTR) | MIT | CIA packaging (v0.18.4) |
| bannertool | MIT | HOME Menu banner and chime |
| Pillow, qrcode (Python) | HPND / BSD | Icon, banner, chime and QR code generation |
| font8.h | from the author's earlier 3DS File Eraser project | 8x8 bitmap font |

## Design choices for the 3DS screens

- Logical desktop: **400x240** (the top screen, 2D mode).
- Top screen: the desktop, drawn into an RGB565 buffer and blitted rotated to
  the 3DS framebuffer layout.
- Bottom screen: a **0.8x touch copy** of the desktop (320x192) plus a 48-pixel
  strip with four large buttons: Start, Desktop, Close, Next. The touch copy
  makes every window and icon reachable with the stylus, and the large buttons
  are easy to hit without a mouse.
- Buttons: A = click, B = close/back, X = Start menu, Y/R = next window,
  L = previous window, SELECT = show desktop, START = Shut Down dialog.
  The Circle Pad or D-pad moves the pointer for one-handed use.
- Only one window per app type (File Manager, Settings, Read Me, Notepad,
  Shut Down) keeps memory small and the taskbar clear.
- Settings are stored as plain `key=value` text in `sdmc:/3ds/WinDS/settings.cfg`.

## Sources checked

- KolibriOS official site: <https://kolibrios.org/en/>
- KolibriOS, Wikipedia: <https://en.wikipedia.org/wiki/KolibriOS>
- MenuetOS official site: <https://www.menuetos.net/>
- MenuetOS, Wikipedia: <https://en.wikipedia.org/wiki/MenuetOS>
- libctru: <https://github.com/devkitPro/libctru>
- devkitPro: <https://devkitpro.org/>
- 3DBrew (3DS hardware and formats): <https://www.3dbrew.org/>
- Project_CTR (makerom): <https://github.com/3DSGuy/Project_CTR>
- FBI (QR install): <https://github.com/Steveice10/FBI>
- hacks.guide (CFW and homebrew guides): <https://hacks.guide/>
