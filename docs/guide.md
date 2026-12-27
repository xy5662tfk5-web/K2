# K2000 Reborn: guide

![The panel](panel.png)

## 1. ROM files

K2000 Reborn runs the original software of the Kurzweil K2000. None of it is included: you need dumps of your K2000's
ROMs, in one folder (or one level below it).

The files can have any name: they are known by their content. The first column is what K2000 Reborn calls each one, for
example when it says what is missing. The last column is a name such dumps often have.

| Name | What it is | Size | Often found as |
|---|---|---|---|
| `eng387_hi` | Engine ROM, OS v3.87C, high half | 512 KB | `Kurzweil-Engine-387C-HI.dat` |
| `eng387_lo` | Engine ROM, OS v3.87C, low half | 512 KB | `Kurzweil-Engine-387C-LO.dat` |
| `su_hi` | Setup ROM v12, high half | 128 KB | `k2j-k2rj_su_hi__v12ts_5e89…u5` |
| `su_lo` | Setup ROM v12, low half | 128 KB | `k2j-k2rj_su_lo__v12ts_2f52…u2` |
| `eng_hi` | Engine ROM, OS v1.0C, high half | 512 KB | `V1.0_HI.BIN` |
| `eng_lo` | Engine ROM, OS v1.0C, low half | 512 KB | `V1.0_LO.BIN` |
| `lcd_font` | The display's font | 1 KB | `lm24014w_0101.bin` |
| `fx` | The effects unit's ROM | 64 KB | `K2audio,v,4.BIN` |
| `pcm1h` | Sample ROM 1, high half | 1 MB | `k2m1h_25da__830106-01…u38` |
| `pcm1l` | Sample ROM 1, low half | 1 MB | `k2m1l_20fe__830107-01…u43` |
| `pcm2h` | Sample ROM 2, high half | 1 MB | `k2m2h_de34__830108-01…u39` |
| `pcm2l` | Sample ROM 2, low half | 1 MB | `k2m2l_1bdf__830109-01…u44` |
| `pcm3h` | Sample ROM 3, high half | 1 MB | `k2m3h_0e87__830110-01…u40` |
| `pcm3l` | Sample ROM 3, low half | 1 MB | `k2m3l_3cde__830111-01…u46` |
| `pcm4h` | Sample ROM 4, high half | 1 MB | `k2m4h_3f2d__830112-01…u42` |
| `pcm4l` | Sample ROM 4, low half | 1 MB | `k2m4l_2e6d__830113-01…u47` |

One OS version is enough; with both you can switch:

- **v3.87C** needs `eng387_hi`, `eng387_lo`, `su_hi` and `su_lo`;
- **v1.0C** needs `eng_hi` and `eng_lo`;
- **both** need the font, the effects ROM and the eight sample ROMs.

Other versions of these ROMs, such as v3.54 or the "J" ones, are not recognized.

Unpack .zip files first.

## 2. First start

Press **Settings**, then **Choose the ROM folder**. A message names what is missing. The very first start sets up the
memory and takes some seconds.

The VST3: copy the folder `K2000 Reborn.vst3` to `C:\Program Files\Common Files\VST3` (Linux: `~/.vst3`) and let your DAW
scan for plugins. In the standalone app, choose your sound card and MIDI inputs with the **Options** button at the top.

## 3. The panel

- Click buttons, drag sliders and wheels. Keys play louder toward their lower end.
- Drag a held key downward to press it harder (aftertouch), or use the **Pressure** slider. Some programs need it: 129
  PressForThunder! only rumbles when pressed. Your keyboard's aftertouch works too.
- A right click presses a button together with its neighbour, as two fingers do on the real one: arrows, Chan/Bank, plus
  and minus, soft buttons 1+2, 3+4, 5+6. On a foot switch it holds the pedal.
- The mouse wheel over the display or the big wheel turns the Alpha Wheel.
- Drag a corner to change the size.

**Settings** has two more choices:

- **Display**: light (dark letters on pale blue) or dark (pale letters on blue, as on a K2500 with its light on).
- **Level**: raises the mix by 6, 12 or 18 dB and holds the peaks below full scale. The K2000's programs differ a lot in
  level, by up to 20 dB between two pads; +12 or +18 dB helps with the soft ones. At 0 dB nothing is held: with the volume
  fully up, the loudest passages go over full scale. Projects saved before this choice existed open at 0 dB.

The volume starts at 80 %. The outputs A to D always carry the K2000's own level.

## 4. OS versions

One version is enough: K2000 Reborn runs the one whose ROMs are in the folder. With both there it starts with v3.87C, and
Settings switches between them; if one is missing, Settings names the files it needs. Each has its own memory with its own
programs, and both are kept. A DAW project opens with the version it was saved with.

## 5. Disks and files

The three drives are below the keyboard. Click one to open an image, make an empty one or eject.

- **Floppy**: images of 720K and 1.44M.
- **SCSI 0, SCSI 1**: hard disk images, CDs as `.iso` or as `.cue` with `.bin`.
- **Loose files**: drop `.KRZ`, `.K25`, `.K26`, `.MID`, `.WAV` or `.AIF` files, or a folder of them, on the window. They
  become a read-only disk at SCSI 1. Names are shortened to the 8 letters the K2000 knows.

To load (v3.87C):

1. Press **Disk**.
2. Turn the wheel until **CurrentDisk** shows the drive: Floppy, SCSI 0 or SCSI 1.
3. Press the soft button **Load**, choose a file with the wheel, press **OK**.
4. Choose the bank, for example 200...299, press **OK**, then **Append** or **Fill**.
5. Press **Program** and go to the bank: 2, 0, 0, Enter.

To save, put in a disk of your own (**New floppy** or **New hard disk** make formatted ones) and press **Save**. What the
K2000 writes goes straight into the image file, so keep copies of images you care about. A disk can't be taken out while the K2000 writes on it. An image that is
write-protected, or open in another program or another K2000 Reborn, is read only.

## 6. What is saved where

- **DAW project**: the K2000's memory, your samples, the panel's controls, and the paths of the disks. If a disk has
  moved, a message names it, and the project remembers it.
- **Standalone app**: the memory and samples in `%APPDATA%\K2000 Reborn` (Linux: `~/.config/K2000 Reborn`), every minute
  and on closing.

## 7. What differs from a real K2000

- Samples survive switching off. On the real one only the programs do.
- 64 MB of sample RAM and the P/RAM option are always fitted. There is no sampling input.
- Macintosh disks and the K2500's own features are not supported.
- OS v1.0C hangs when a disk is taken out while it loads, or can't be read; this is in the original software. Settings,
  **Restart machine** starts it again. v3.87C shows an error instead.
