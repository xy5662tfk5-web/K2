"""Collect the 16 ROM files the emulator knows (OS v1.0C and v3.87C): python get_roms.py <research roms folder> [out folder]"""
import hashlib, pathlib, sys, zipfile

src = pathlib.Path(sys.argv[1])
out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else pathlib.Path(__file__).parent.parent / "roms"


def path(pattern):
    found = list(src.glob(pattern))
    if len(found) != 1:
        sys.exit(f"{len(found)} files match {src / pattern}, need exactly 1")
    return found[0]


def one(pattern):
    return path(pattern).read_bytes()


def sample_rom(chip):
    """a sample ROM; its file name holds the sum of its bytes, as printed on the chip"""
    f = path(f"k2000/k2m{chip}_*")
    data = f.read_bytes()
    if len(data) != 1 << 20 or f"{sum(data) & 0xFFFF:04x}" != f.name.split("_")[1]:
        sys.exit(f"{f}: wrong size or checksum")
    return data


def interleave(hi, lo):
    image = bytearray(len(hi) + len(lo))
    image[0::2], image[1::2] = hi, lo
    return image


def check(name, image, md5):
    got = hashlib.md5(image).hexdigest()
    if not got.startswith(md5):
        sys.exit(f"{name}: MD5 is {got}, expected {md5}...")


def unzip(name, *members):
    if not (src / name).is_file():
        sys.exit(f"missing {src / name}")
    with zipfile.ZipFile(src / name) as z:
        return [z.read(m) for m in members]


eng_hi, eng_lo = unzip("Kurzweil_K2000_v1.0_Calvin.zip", "V1.0_HI.BIN", "V1.0_LO.BIN")
eng387_hi, eng387_lo = unzip("Kurzweil K2000 v3.87C (Calvin) OS Firmware ROMs.zip", "Kurzweil-Engine-387C-HI.dat", "Kurzweil-Engine-387C-LO.dat")
(fx,) = unzip("Kurzweil-K2000-v3.54-_Janis_-OS-Audio-extra.zip", "KurzweilK2000/K2audio,v,4.BIN")
su_hi, su_lo = one("k2000/*su_hi*v12ts*"), one("k2000/*su_lo*v12ts*")
font = one("lm24014w_0101.bin")
check("engine ROM", interleave(eng_hi, eng_lo), "a74c772b")
check("v3.87C engine ROM", interleave(eng387_hi, eng387_lo), "e12566f7")
check("setup ROM", interleave(su_hi, su_lo), "25c69a33")
check("effects ROM", fx, "ff58bb86")
if len(font) != 1024:
    sys.exit("lm24014w_0101.bin is not 1024 bytes")

files = {"eng_hi": eng_hi, "eng_lo": eng_lo, "eng387_hi": eng387_hi, "eng387_lo": eng387_lo, "su_hi": su_hi, "su_lo": su_lo, "lcd_font": font, "fx": fx}
files.update({f"pcm{c}": sample_rom(c) for c in ("1h", "1l", "2h", "2l", "3h", "3l", "4h", "4l")})
out.mkdir(parents=True, exist_ok=True)
for name, data in files.items():
    (out / f"{name}.bin").write_bytes(data)
    print(f"{name}.bin {len(data)}")
