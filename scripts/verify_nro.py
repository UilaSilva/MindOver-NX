#!/usr/bin/env python3
"""Validate the container structure of a Nintendo Switch NRO and its ELF."""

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


def c_string(data: bytes) -> str:
    return data.split(b"\0", 1)[0].decode("utf-8", errors="strict")


def validate(nro_path: Path, elf_path: Path) -> None:
    nro = nro_path.read_bytes()
    if len(nro) < 0x50 or nro[0x10:0x14] != b"NRO0":
        raise ValueError("assinatura NRO0 ausente ou arquivo truncado")

    nro0_size = struct.unpack_from("<I", nro, 0x18)[0]
    if not 0x90 <= nro0_size <= len(nro):
        raise ValueError(f"tamanho da imagem NRO inválido: {nro0_size}")

    segments = struct.unpack_from("<6I", nro, 0x20)
    segment_sizes: list[int] = []
    for index, name in enumerate(("text", "rodata", "data")):
        offset, size = segments[index * 2 : index * 2 + 2]
        if size == 0 or offset + size > nro0_size:
            raise ValueError(f"segmento {name} inválido: offset={offset}, size={size}")
        segment_sizes.append(size)

    aset_offset = nro0_size
    if aset_offset + 56 > len(nro) or nro[aset_offset : aset_offset + 4] != b"ASET":
        raise ValueError("cabeçalho ASET ausente após a imagem NRO")
    aset_version = struct.unpack_from("<I", nro, aset_offset + 4)[0]
    if aset_version != 0:
        raise ValueError(f"versão ASET não suportada: {aset_version}")
    icon_offset, icon_size, nacp_offset, nacp_size, romfs_offset, romfs_size = struct.unpack_from(
        "<QQQQQQ", nro, aset_offset + 8
    )
    assets = (
        ("ícone", icon_offset, icon_size),
        ("NACP", nacp_offset, nacp_size),
        ("RomFS", romfs_offset, romfs_size),
    )
    for name, offset, size in assets:
        if size and (offset < 56 or aset_offset + offset + size > len(nro)):
            raise ValueError(f"intervalo do asset {name} inválido: offset={offset}, size={size}")
    if nacp_size not in (0, 0x4000):
        raise ValueError(f"tamanho NACP inesperado: {nacp_size}")

    title = author = version = None
    if nacp_size:
        nacp = nro[aset_offset + nacp_offset : aset_offset + nacp_offset + nacp_size]
        title = c_string(nacp[:0x200])
        author = c_string(nacp[0x200:0x300])
        version = c_string(nacp[0x3060:0x3070])

    elf = elf_path.read_bytes()
    if len(elf) < 64 or elf[:4] != b"\x7fELF":
        raise ValueError("ELF inválido ou truncado")
    if elf[4] != 2 or elf[5] != 1 or struct.unpack_from("<H", elf, 18)[0] != 183:
        raise ValueError("ELF não é ELF64 little-endian AArch64 (EM_AARCH64=183)")
    elf_type = struct.unpack_from("<H", elf, 16)[0]
    phoff = struct.unpack_from("<Q", elf, 32)[0]
    phentsize, phnum = struct.unpack_from("<HH", elf, 54)
    if phentsize < 56 or phoff + phentsize * phnum > len(elf):
        raise ValueError("tabela de program headers ELF inválida")

    shoff = struct.unpack_from("<Q", elf, 40)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", elf, 58)
    if shentsize < 64 or shoff + shentsize * shnum > len(elf) or shstrndx >= shnum:
        raise ValueError("tabela de section headers ELF inválida")
    shstr_pos = shoff + shstrndx * shentsize
    shstr_offset, shstr_size = struct.unpack_from("<QQ", elf, shstr_pos + 24)
    if shstr_offset + shstr_size > len(elf):
        raise ValueError("tabela ELF de nomes de seção inválida")
    shstr = elf[shstr_offset : shstr_offset + shstr_size]
    section_info: dict[str, tuple[int, int]] = {}
    relocation_sections: list[tuple[str, int]] = []
    for index in range(shnum):
        pos = shoff + index * shentsize
        name_off = struct.unpack_from("<I", elf, pos)[0]
        section_size = struct.unpack_from("<Q", elf, pos + 32)[0]
        if name_off >= len(shstr):
            continue
        end = shstr.find(b"\0", name_off)
        if end < 0:
            continue
        section_name = shstr[name_off:end].decode("ascii", errors="replace")
        if section_name in {".tdata", ".tbss", ".bss"}:
            section_info[section_name] = (section_size, index)
        if section_name.startswith(".rel"):
            relocation_sections.append((section_name, section_size))

    load_segments = 0
    tls_segments = 0
    bss_bytes = 0
    for index in range(phnum):
        pos = phoff + index * phentsize
        p_type = struct.unpack_from("<I", elf, pos)[0]
        if p_type == 1:  # PT_LOAD
            load_segments += 1
            p_filesz, p_memsz = struct.unpack_from("<QQ", elf, pos + 32)
            if p_memsz < p_filesz:
                raise ValueError(f"ELF PT_LOAD {index} tem p_memsz menor que p_filesz")
            bss_bytes += p_memsz - p_filesz
        elif p_type == 7:  # PT_TLS
            tls_segments += 1
    if load_segments == 0:
        raise ValueError("ELF não contém segmento PT_LOAD")

    print(f"NRO: OK; bytes={len(nro)}; SHA-256={sha256(nro_path)}")
    print(f"NRO0: OK; bytes={nro0_size}; text/rodata/data={segment_sizes}")
    print(f"ASET v{aset_version}: icon={icon_size} bytes, NACP={nacp_size} bytes, RomFS={romfs_size} bytes")
    if title is not None:
        print(f"NACP: title={title!r}, author={author!r}, version={version!r}")
    print(
        f"ELF: OK; ELF64 little-endian AArch64; type={elf_type}; "
        f"bytes={len(elf)}; SHA-256={sha256(elf_path)}"
    )
    print(f"Program headers: PT_LOAD={load_segments}, PT_TLS={tls_segments}, load BSS={bss_bytes} bytes")
    tls_summary = ", ".join(f"{name}={size} bytes" for name, (size, _) in section_info.items() if name in {".tdata", ".tbss"}) or "ausente"
    reloc_summary = ", ".join(f"{name}={size} bytes" for name, size in relocation_sections) or "nenhuma seção .rel*"
    print(f"Seções TLS/BSS: {tls_summary}; .bss={section_info.get('.bss', (0, 0))[0]} bytes")
    print(f"Seções de relocação: {reloc_summary}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--nro", required=True, type=Path)
    parser.add_argument("--elf", required=True, type=Path)
    args = parser.parse_args()
    try:
        validate(args.nro, args.elf)
    except (OSError, ValueError, struct.error) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
