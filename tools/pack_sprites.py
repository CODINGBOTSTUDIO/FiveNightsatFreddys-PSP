#!/usr/bin/env python3
"""
Pakowanie plikow PNG do archiwum FPS1 (sprites.bin).

Uzycie (z glownego katalogu projektu):
    python3 tools/pack_sprites.py "Five Nights at Freddy's PSP/romfs/sprites.bin" "Five Nights at Freddy's PSP/romfs/gfx"

Format FPS1:
    Header: 16 bajtow
        magic      4B   "FPS1"
        count      u32  liczba wpisow
        dataStart  u32  offset poczatku danych (po indeksie)
        reserved   u32
    Entry:  128 bajtow
        name       96B  sciezka relative do katalogu gry, np. "romfs/gfx/menu/logo.png"
        offset     u32  offset danych PNG w archiwum
        size       u32  rozmiar skompresowanego PNG w bajtach
        width      u16  szerokosc (z IHDR)
        height     u16  wysokosc (z IHDR)
        pixfmt     u8   docelowy format GU_PSM_* (0=5650, 3=8888, 4=4444, 5=5551)
        flags      u8   zarezerwowane
        reserved   u32
    Dane:   skompresowane pliki PNG, wyrrownane do 16 bajtow.
"""

import os
import struct
import sys
import tempfile

NAME_LEN = 96
ENTRY_SIZE = 128
HEADER_SIZE = 16
ALIGN = 16

MAGIC = b"FPS1"

PNG_SIG = b"\x89PNG\r\n\x1a\n"

# GU_PSM_5650=0, GU_PSM_8888=3, GU_PSM_4444=4, GU_PSM_5551=5
# (identycznie jak w mixerze: format jest podawany przez wywolujacego)


def align_up(value, alignment):
    return (value + alignment - 1) // alignment * alignment


def normalize_path(path):
    return path.replace("\\", "/")


def collect_files(inputs):
    files = []

    for path in inputs:
        path = normalize_path(path).rstrip("/")

        if os.path.isdir(path):
            for directory, _, names in os.walk(path):
                for name in names:
                    if name.lower().endswith(".png"):
                        files.append(
                            normalize_path(
                                os.path.join(directory, name)
                            )
                        )

        elif os.path.isfile(path):
            if not path.lower().endswith(".png"):
                sys.exit("Nie jest to plik PNG: " + path)

            files.append(path)

        else:
            sys.exit("Brak: " + path)

    return sorted(set(files))


def get_archive_name(path):
    marker = "romfs/"

    if marker in path:
        name = path[path.rfind(marker):]
    else:
        name = path

    encoded = name.encode("utf-8")

    if len(encoded) >= NAME_LEN:
        sys.exit(
            "Nazwa za dluga (maks. %d bajtow UTF-8): " % (NAME_LEN - 1) + name
        )

    return name


def read_png_header(path):
    """Zwraca (width, height) z naglowka IHDR lub None przy bledzie."""
    try:
        with open(path, "rb") as fh:
            head = fh.read(24)
    except OSError:
        return None

    if len(head) < 24 or head[:8] != PNG_SIG:
        return None

    if head[12:16] != b"IHDR":
        return None

    width, height = struct.unpack(">II", head[16:24])

    if width == 0 or height == 0 or width > 4096 or height > 4096:
        return None

    return width, height


def build_archive(output, files, pixfmt=0):
    entries = []
    blobs = []
    used_names = set()

    for path in files:
        name = get_archive_name(path)

        if name in used_names:
            sys.exit("Powtorzona nazwa w archiwum: " + name)

        used_names.add(name)

        dims = read_png_header(path)

        if dims is None:
            sys.exit(path + ": niepoprawny naglowek PNG")

        width, height = dims

        try:
            with open(path, "rb") as fh:
                blob = fh.read()
        except OSError as error:
            sys.exit(f"{path}: blad odczytu: {error}")

        entries.append([
            name,
            0,
            len(blob),
            width,
            height,
            pixfmt,   # docelowy format GU_PSM_*
            0    # flags
        ])

        blobs.append(blob)

    if len(entries) > 0xFFFFFFFF:
        sys.exit("Za duzo plikow w archiwum")

    data_start = align_up(
        HEADER_SIZE + ENTRY_SIZE * len(entries),
        ALIGN
    )

    output_dir = os.path.dirname(os.path.abspath(output))

    if not os.path.isdir(output_dir):
        sys.exit("Brak katalogu docelowego: " + output_dir)

    temp_path = None

    try:
        with tempfile.NamedTemporaryFile(
            mode="w+b",
            dir=output_dir,
            delete=False
        ) as fh:
            temp_path = fh.name

            fh.write(b"\0" * data_start)

            for entry, blob in zip(entries, blobs):
                padding = (-fh.tell()) % ALIGN

                if padding:
                    fh.write(b"\0" * padding)

                offset = fh.tell()

                if offset > 0xFFFFFFFF:
                    sys.exit("Archiwum przekracza limit offsetu 4 GB")

                entry[1] = offset

                fh.write(blob)

                if fh.tell() > 0xFFFFFFFF:
                    sys.exit("Archiwum przekracza limit 4 GB")

            fh.seek(0)

            fh.write(
                struct.pack(
                    "<4sIII",
                    MAGIC,
                    len(entries),
                    data_start,
                    0
                )
            )

            for name, offset, size, width, height, pixfmt, flags in entries:
                packed = struct.pack(
                    "<96sIIHHBBI",
                    name.encode("utf-8"),
                    offset,
                    size,
                    width,
                    height,
                    pixfmt,
                    flags,
                    0
                )
                fh.write(packed + b"\0" * (ENTRY_SIZE - len(packed)))

            fh.flush()
            os.fsync(fh.fileno())

        os.replace(temp_path, output)
        temp_path = None

    except OSError as error:
        sys.exit(f"Blad zapisu {output}: {error}")

    finally:
        if temp_path and os.path.exists(temp_path):
            try:
                os.remove(temp_path)
            except OSError:
                pass

    size = os.path.getsize(output)

    print(
        f"{output}: {len(entries)} plikow, "
        f"{size / 1048576.0:.2f} MB"
    )


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)

    output = normalize_path(sys.argv[1])
    pixfmt = 0

    files = collect_files(sys.argv[2:])

    if len(sys.argv) > 3 and sys.argv[3].startswith("-f="):
        try:
            pixfmt = int(sys.argv[3][3:], 0)
        except ValueError:
            sys.exit("Niepoprawny format: " + sys.argv[3])

        if pixfmt not in (0, 3, 4, 5):
            sys.exit("Dozwolone formaty: 0 (5650), 3 (8888), 4 (4444), 5 (5551)")

    if not files:
        sys.exit("Brak plikow PNG")

    build_archive(output, files, pixfmt)


if __name__ == "__main__":
    main()
