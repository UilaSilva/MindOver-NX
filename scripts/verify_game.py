#!/usr/bin/env python3
"""Verify the user's own extracted Crash: Mind Over Mutant game folder.

This script reads the XEX header and file metadata only. It does not download,
extract, alter, or redistribute game files.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
from pathlib import Path

EXPECTED_XEX_SIZE = 6_004_736
EXPECTED_XEX_SHA256 = "1D61E3502C945F5742A94F439E1BC4A95CCCA978EE7058D9CAC9224D3CEC8F9D"
EXPECTED_MEDIA_ID = 0x62E15E8E
EXPECTED_TITLE_ID = 0x565507FA
EXPECTED_VERSION = 0x00000001

REQUIRED_RCF = (
    "default.rcf",
    "movie1.rcf",
    "movie2.rcf",
    "danish.rcf",
    "dutch.rcf",
    "english.rcf",
    "finnish.rcf",
    "french.rcf",
    "german.rcf",
    "italian.rcf",
    "norway.rcf",
    "spanish.rcf",
    "swedish.rcf",
)
EXPECTED_RCF_SIZES = {
    "default.rcf": 991_514_684,
    "movie1.rcf": 1_402_164_760,
    "movie2.rcf": 1_405_528_708,
    "danish.rcf": 265_390_140,
    "dutch.rcf": 263_602_236,
    "english.rcf": 268_060_732,
    "finnish.rcf": 252_270_652,
    "french.rcf": 260_720_700,
    "german.rcf": 265_664_572,
    "italian.rcf": 258_738_236,
    "norway.rcf": 246_855_740,
    "spanish.rcf": 258_037_820,
    "swedish.rcf": 253_286_460,
}


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest().upper()


def execution_id(xex: Path) -> tuple[int, int, int, int, int]:
    with xex.open("rb") as stream:
        header = stream.read(0x18)
        if len(header) < 0x18 or header[:4] != b"XEX2":
            raise ValueError("default.xex não possui cabeçalho XEX2")
        count = struct.unpack_from(">I", header, 0x14)[0]
        if count > 4096:
            raise ValueError(f"quantidade inválida de cabeçalhos opcionais: {count}")
        stream.seek(0x18)
        table = stream.read(count * 8)
        if len(table) != count * 8:
            raise ValueError("tabela de cabeçalhos opcionais incompleta")
        exec_offset = None
        for index in range(count):
            key, value = struct.unpack_from(">II", table, index * 8)
            if key == 0x00040006:
                exec_offset = value
                break
        if exec_offset is None:
            raise ValueError("XEX não contém o Execution ID")
        stream.seek(exec_offset)
        data = stream.read(24)
        if len(data) != 24:
            raise ValueError("Execution ID fora dos limites do arquivo")
    media, version, base_version, title, platform, exe_type, disc, disc_count, save_id = struct.unpack(
        ">IIII4BI", data
    )
    return media, version, base_version, title, (platform << 24) | (exe_type << 16) | (disc << 8) | disc_count


def version_string(value: int) -> str:
    return f"{(value >> 28) & 15}.{(value >> 24) & 15}.{(value >> 8) & 65535}.{value & 255}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game-dir", required=True, type=Path, help="pasta extraída da sua cópia legítima")
    args = parser.parse_args()

    root = args.game_dir.expanduser().resolve()
    xex = root / "default.xex"
    if not xex.is_file():
        parser.error(f"arquivo não encontrado: {xex}")
    if xex.stat().st_size != EXPECTED_XEX_SIZE:
        parser.error(f"default.xex tem {xex.stat().st_size} bytes; esperado: {EXPECTED_XEX_SIZE}")

    digest = sha256(xex)
    if digest != EXPECTED_XEX_SHA256:
        parser.error(f"SHA-256 do default.xex não corresponde à build validada: {digest}")

    media, version, base_version, title, disc_info = execution_id(xex)
    platform, exe_type, disc, discs = (disc_info >> 24) & 255, (disc_info >> 16) & 255, (disc_info >> 8) & 255, disc_info & 255
    if (
        media != EXPECTED_MEDIA_ID
        or title != EXPECTED_TITLE_ID
        or version != EXPECTED_VERSION
        or base_version != EXPECTED_VERSION
    ):
        parser.error(
            "XEX2 é válido, mas não corresponde à cópia testada: "
            f"Media ID={media:08X}, Title ID={title:08X}, versão={version_string(version)}"
        )

    missing = [name for name in REQUIRED_RCF if not (root / name).is_file()]
    if missing:
        parser.error("faltam arquivos RCF: " + ", ".join(missing))
    wrong_size = [
        f"{name} ({(root / name).stat().st_size} bytes; esperado {expected} bytes)"
        for name, expected in EXPECTED_RCF_SIZES.items()
        if (root / name).stat().st_size != expected
    ]
    if wrong_size:
        parser.error("tamanho de RCF incompatível com a cópia testada: " + "; ".join(wrong_size))

    print("Cópia compatível com a versão verificada.")
    print(f"default.xex: {xex.stat().st_size} bytes; SHA-256 {digest}")
    print(f"Title ID: {title:08X}; Media ID: {media:08X}")
    print(f"Versão/base do XEX: {version_string(version)}/{version_string(base_version)}")
    print(f"Plataforma={platform:02X}; tipo={exe_type:02X}; disco={disc}/{discs}")
    print(f"RCFs obrigatórios presentes: {len(REQUIRED_RCF)}")
    print("Região: não é determinada pelo XEX; consulte o rótulo da sua própria mídia.")
    print("Arquivos adicionais (por exemplo, script/ e shaders/) não foram alterados nem auditados.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
