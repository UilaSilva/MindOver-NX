#!/usr/bin/env python3
"""Validate the private v1.0.0 Switch package and its embedded assets."""

from __future__ import annotations

import argparse
import hashlib
import struct
from pathlib import Path


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest().upper()


def read_jpeg_dimensions(data: bytes) -> tuple[int, int]:
    if not data.startswith(b"\xff\xd8"):
        raise ValueError("ícone incorporado não começa com a assinatura JPEG SOI")
    pos = 2
    sof = {0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF}
    while pos + 4 <= len(data):
        if data[pos] != 0xFF:
            pos += 1
            continue
        while pos < len(data) and data[pos] == 0xFF:
            pos += 1
        if pos >= len(data):
            break
        marker = data[pos]
        pos += 1
        if marker in {0xD8, 0xD9} or 0xD0 <= marker <= 0xD7 or marker == 0x01:
            continue
        if pos + 2 > len(data):
            break
        length = int.from_bytes(data[pos : pos + 2], "big")
        if length < 2 or pos + length > len(data):
            break
        if marker in sof:
            if length < 7:
                break
            height = int.from_bytes(data[pos + 3 : pos + 5], "big")
            width = int.from_bytes(data[pos + 5 : pos + 7], "big")
            return width, height
        pos += length
    raise ValueError("não foi possível localizar as dimensões SOF do JPEG")


def c_string(data: bytes) -> str:
    return data.split(b"\0", 1)[0].decode("utf-8", errors="strict")


def validate(args: argparse.Namespace) -> None:
    nro_path = args.nro
    elf_path = args.elf
    icon_path = args.icon
    baseline_path = args.baseline
    for path in (nro_path, elf_path, icon_path):
        if not path.is_file():
            raise FileNotFoundError(f"arquivo não encontrado: {path}")

    elf = elf_path.read_bytes()[:24]
    if len(elf) < 24 or elf[:4] != b"\x7fELF":
        raise ValueError("ELF inválido")
    if elf[4] != 2 or elf[5] != 1 or struct.unpack_from("<H", elf, 18)[0] != 183:
        raise ValueError("ELF não é ELF64 little-endian para AArch64 (EM_AARCH64=183)")

    nro = nro_path.read_bytes()
    if len(nro) < 0x50 or nro[0x10:0x14] != b"NRO0":
        raise ValueError("assinatura NRO0 ausente")
    nro0_size = struct.unpack_from("<I", nro, 0x18)[0]
    if nro0_size < 0x90 or nro0_size > len(nro):
        raise ValueError(f"tamanho NRO0 inválido: {nro0_size}")
    segments = struct.unpack_from("<6I", nro, 0x20)
    for index in range(3):
        offset, size = segments[index * 2 : index * 2 + 2]
        if size == 0 or offset + size > nro0_size:
            raise ValueError(f"segmento NRO {index} inválido: offset={offset}, size={size}")

    aset_offset = nro0_size
    if nro[aset_offset : aset_offset + 4] != b"ASET" or aset_offset + 56 > len(nro):
        raise ValueError("cabeçalho ASET não está logo após a imagem NRO0")
    aset_version = struct.unpack_from("<I", nro, aset_offset + 4)[0]
    if aset_version != 0:
        raise ValueError(f"versão ASET inesperada: {aset_version}")
    icon_offset, icon_size, nacp_offset, nacp_size, romfs_offset, romfs_size = struct.unpack_from(
        "<QQQQQQ", nro, aset_offset + 8
    )
    if icon_size == 0 or nacp_size != 0x4000:
        raise ValueError(f"ícone/NACP ausente ou com tamanho inesperado: {icon_size}/{nacp_size}")
    for name, offset, size in (
        ("ícone", icon_offset, icon_size),
        ("NACP", nacp_offset, nacp_size),
        ("RomFS", romfs_offset, romfs_size),
    ):
        if size and (offset < 56 or aset_offset + offset + size > len(nro)):
            raise ValueError(f"intervalo {name} fora do NRO")

    icon = nro[aset_offset + icon_offset : aset_offset + icon_offset + icon_size]
    expected_icon = icon_path.read_bytes()
    if icon != expected_icon:
        raise ValueError("os bytes do JPEG incorporado não correspondem ao icon.jpg local")
    dimensions = read_jpeg_dimensions(icon)
    if dimensions != (256, 256):
        raise ValueError(f"ícone precisa ser 256x256; recebeu {dimensions[0]}x{dimensions[1]}")

    nacp = nro[aset_offset + nacp_offset : aset_offset + nacp_offset + nacp_size]
    name = c_string(nacp[0:0x200])
    author = c_string(nacp[0x200:0x300])
    version = c_string(nacp[0x3060:0x3070])
    if name != "Crash: Mind Over Mutant":
        raise ValueError(f"título NACP incorreto: {name!r}")
    if version != "1.0.0":
        raise ValueError(f"versão NACP incorreta: {version!r}")
    if author != "MindOver-NX":
        raise ValueError(f"autor NACP inesperado: {author!r}")

    code_unchanged = "not-compared"
    if baseline_path:
        if not baseline_path.is_file():
            raise FileNotFoundError(f"NRO base não encontrado: {baseline_path}")
        baseline = baseline_path.read_bytes()
        if baseline[0x10:0x14] != b"NRO0":
            raise ValueError("NRO base inválido")
        baseline_size = struct.unpack_from("<I", baseline, 0x18)[0]
        if baseline_size != nro0_size:
            raise ValueError("o tamanho da imagem executável difere do NRO base")
        if baseline[0x10:baseline_size] != nro[0x10:nro0_size]:
            raise ValueError("a imagem NRO0 mudou em relação ao build base")
        code_unchanged = "yes"

    print(f"NRO: OK ({len(nro)} bytes, SHA-256 {sha256(nro_path)})")
    print(f"ELF: OK AArch64 ({elf_path.stat().st_size} bytes, SHA-256 {sha256(elf_path)})")
    print(f"NACP: OK title={name!r}, version={version}, author={author}")
    print(f"Icon: OK JPEG {dimensions[0]}x{dimensions[1]}, {icon_size} bytes, SHA-256 {hashlib.sha256(icon).hexdigest().upper()}")
    print(f"NRO0 payload equal to baseline: {code_unchanged}")
    print(f"Segments: text={segments[1]} rodata={segments[3]} data={segments[5]}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--nro", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--icon", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, help="NRO anterior, para provar que o payload executável não mudou")
    args = parser.parse_args()
    try:
        validate(args)
    except (OSError, ValueError, struct.error) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
