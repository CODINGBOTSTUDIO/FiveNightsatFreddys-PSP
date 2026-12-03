#!/usr/bin/env python3
"""
Pakowanie plikow WAV do archiwum FPK2.

Uzycie (z glownego katalogu projektu):
    python3 tools/pack_audio.py romfs/audio.bin romfs/sfx romfs/ambience romfs/music

Format FPK2:
    Header: 16 bytes
    Entry:  64 bytes
    Name:   48 bytes
    Audio:  PCM signed 16-bit little-endian
    Align:  16 bytes
"""

import os
import struct
import sys
import wave
import tempfile

NAME_LEN = 48
ALIGN = 16

HEADER_SIZE = 16
ENTRY_SIZE = 64

MAGIC = b"FPK2"

SUPPORTED_RATES = (11025, 16000, 22050, 44100)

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
                    if name.lower().endswith(".wav"):
                        files.append(
                            normalize_path(
                                os.path.join(directory, name)
                            )
                        )

        elif os.path.isfile(path):
            if not path.lower().endswith(".wav"):
                sys.exit("Nie jest to plik WAV: " + path)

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
            "Nazwa za dluga (maks. 47 bajtow UTF-8): " + name
        )

    return name


def read_wav(path):
    try:
        with wave.open(path, "rb") as wav:
            channels = wav.getnchannels()
            sample_width = wav.getsampwidth()
            rate = wav.getframerate()
            frames = wav.getnframes()
            compression = wav.getcomptype()

            if compression != "NONE":
                sys.exit(path + ": wymagany nieskompresowany PCM")

            if channels not in (1, 2):
                sys.exit(path + ": tylko mono/stereo")

            if sample_width not in (1, 2):
                sys.exit(path + ": tylko PCM 8/16 bit")

            if rate not in SUPPORTED_RATES:
                sys.exit(
                    f"{path}: nieobslugiwana czestotliwosc {rate} Hz"
                )

            expected = frames * channels * sample_width
            raw = wav.readframes(frames)

            if len(raw) != expected:
                sys.exit(path + ": niekompletne dane PCM")

    except (wave.Error, EOFError, OSError) as error:
        sys.exit(f"{path}: blad odczytu WAV: {error}")

    # Zachowujemy oryginalny format PCM.
    # 8-bit WAV: unsigned PCM
    # 16-bit WAV: signed little-endian PCM

    if sample_width == 2 and sys.byteorder == "big":
        raw = bytearray(raw)
        for i in range(0, len(raw), 2):
            raw[i], raw[i + 1] = raw[i + 1], raw[i]
        raw = bytes(raw)

    return raw, frames, rate, channels, sample_width


def build_archive(output, files):
    entries = []
    blobs = []
    used_names = set()

    for path in files:
        name = get_archive_name(path)

        if name in used_names:
            sys.exit("Powtorzona nazwa w archiwum: " + name)

        used_names.add(name)

        raw, frames, rate, channels, sample_width = read_wav(path)

        channel_flags = channels

        if sample_width == 1:
            channel_flags |= 0x80000000

        entries.append([
            name,
            0,
            frames,
            rate,
            channel_flags
        ])

        blobs.append(raw)

    # Sprawdzenie limitu liczby wpisow.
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
        # Plik tymczasowy zapobiega pozostawieniu uszkodzonego
        # archiwum, jesli zapis nie powiedzie sie w polowie.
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

            # Zapis naglowka i indeksu.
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

            for name, offset, frames, rate, channels in entries:
                fh.write(
                    struct.pack(
                        "<48sIIII",
                        name.encode("utf-8"),
                        offset,
                        frames,
                        rate,
                        channels
                    )
                )

            fh.flush()
            os.fsync(fh.fileno())

        # Atomowa podmiana pliku docelowego.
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

    files = collect_files(sys.argv[2:])

    if not files:
        sys.exit("Brak plikow WAV")

    build_archive(output, files)


if __name__ == "__main__":
    main()
