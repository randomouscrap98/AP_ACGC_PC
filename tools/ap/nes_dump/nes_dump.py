#!/usr/bin/env python3
# Extract AC's NES ROMs (famicom.arc on the user's disc) to ignore/out/tools/nes_dump/roms/ (never commit) and identify them by
# headerless MD5 against No-Intro. AC builds have their own No-Intro entries ("(Animal Crossing)"): those differ from
# the cartridge releases, so RAM maps / TAS movies for the cartridge may not fit them.
# usage: nes_dump.py   (prints the table, writes roms/NN_<file>.nes)
import hashlib
import os
import sys
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import gc_disc  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "../../../ignore/out/tools/nes_dump/roms"))

# Headerless MD5 (data[16:]) -> No-Intro name. From No-Intro DAT-o-MATIC via
# gist.github.com/sethmlarson/1fa8c95b9f7afbdb85252e4d321b1d5b (fetched 2026-10-14)
NO_INTRO = {
    "0033972cb952bbbc4f04217decdaf3a7": "Mahjong (Japan) (Rev 2) (Animal Crossing)",
    "0dd95c3047bb0336823c39fefb7639c3": "Donkey Kong (World) (Rev 1) (Animal Crossing)",
    "1ca706896a8d4f2a2b5480d941130a4a": "Donkey Kong Jr. Math (USA, Europe)",
    "1de41e13a2e691a8cc13b757a46ae3b8": "Clu Clu Land (World) (Animal Crossing)",
    "27b4479df4228d48986698ffb94e9f6b": "Punch-Out!! (USA)",
    "28c4a5b81feb4033acee9d67852d8ffc": "Gomoku Narabe Renju (Japan) (Animal Crossing)",
    "2bf3976d15ec25a756846465a16b064c": "Excitebike (Japan, USA) (En) (Animal Crossing)",
    "5f37d85ba0f296bd471cd674d63cb640": "Legend of Zelda, The (USA) (Rev 1) (Animal Crossing)",
    "8e3630186e35d477231bf8fd50e54cdd": "Super Mario Bros. (World)",
    "70c309cb6b9ead20c06d554cf48b3993": "Balloon Fight (USA)",
    "108fea367dc5ba9a691b3500fc1464b4": "Baseball (USA, Europe) (Animal Crossing)",
    "6631ceac1aaef8efb063a34da86bacb1": "Donkey Kong Jr. (World) (Rev 1) (Animal Crossing)",
    "a2b5bddb4c7a5a39c8fac13e64494c9a": "Donkey Kong 3 (World)",
    "bec7fa447c1c8e13a87bd4a5685ce563": "Wario's Woods (USA)",
    "bfab5f738adb919f1ba389f5c38deb67": "Pinball (Japan, USA) (En) (Animal Crossing)",
    "c9c94df2ebb19bd6d717b2cfbf977574": "Ice Climber (USA, Europe, Asia) (En)",
    "c432b613606c41bafa4a09470d75e75f": "Soccer (Japan, USA) (En)",
    "cbb2c477a37b28517e330d1c562049f8": "Tennis (Japan, USA) (En) (Animal Crossing)",
    "d67ee6a0a7af959c417ce894470a49cb": "Mario Bros. (World) (Animal Crossing)",
    "f0d94f25db202c935cd8f1cdde10a0aa": "Golf (USA, Asia) (En)",
}


def main():
    os.makedirs(OUT, exist_ok=True)
    files = gc_disc.rarc_files(gc_disc.gc_file("famicom.arc"))
    for name, data in sorted(files.items()):
        if data[:4] != b"NES\x1a":
            continue  # GBA multiboot images, textures, FDS disk
        body = data[16:]
        md5 = hashlib.md5(body).hexdigest()
        out = name.replace(".szs", "").rsplit(".", 1)[0] + ".nes"
        with open(os.path.join(OUT, out), "wb") as f:
            f.write(data)
        print(f"{out:26} {len(data):7}  crc32 {zlib.crc32(body):08x}  md5 {md5}  {NO_INTRO.get(md5, '?? not in table')}")


if __name__ == "__main__":
    main()
