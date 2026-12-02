#!/usr/bin/env python3
"""Compile the pinned MindOver-Recomp GLSL into C++ SPIR-V word headers."""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import struct
import subprocess
import sys


SHADERS = (
    "simple.vert", "simple.frag", "bink.vert", "bink.frag",
    "lit.vert", "lit.frag", "character.vert", "character.frag",
    "shadow.vert", "shadow.frag", "reflect.vert", "reflect.frag",
    "particle.vert", "particle.frag", "water.vert", "water.frag",
    "dof.vert", "dof.frag", "fxgrid.frag", "bumpmega.vert",
    "bumpmega.frag", "depth_copy.vert", "depth_copy.frag",
    "depth_copy_single.frag", "present.vert", "present.frag",
)


def run(args: list[str]) -> None:
    print("+", subprocess.list2cmdline(args), flush=True)
    subprocess.run(args, check=True)


def sha256(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def version(executable: pathlib.Path) -> str:
    result = subprocess.run([str(executable.resolve()), "--version"], check=True,
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return result.stdout.splitlines()[0].strip() if result.stdout else "version output empty"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-root", type=pathlib.Path, required=True,
                        help="MindOver-Recomp src/native/shaders directory")
    parser.add_argument("--glslang", type=pathlib.Path, required=True)
    parser.add_argument("--spirv-opt", type=pathlib.Path, required=True)
    parser.add_argument("--spirv-val", type=pathlib.Path, required=True)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()

    source_root = args.source_root.resolve()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    temporary = output / ".tmp"
    temporary.mkdir(exist_ok=True)

    entries = []
    for name in SHADERS:
        source = source_root / name
        raw_spv = temporary / f"{name}.raw.spv"
        optimized_spv = temporary / f"{name}.spv"
        header = output / f"{name}.h"
        if not source.is_file():
            raise FileNotFoundError(source)

        run([str(args.glslang.resolve()), "-V", "--target-env", "vulkan1.0",
             "-I" + str(source_root), "-o", str(raw_spv), str(source)])
        run([str(args.spirv_opt.resolve()), "-O", str(raw_spv), "-o", str(optimized_spv)])
        run([str(args.spirv_val.resolve()), "--target-env", "vulkan1.0", str(optimized_spv)])

        data = optimized_spv.read_bytes()
        if len(data) == 0 or len(data) % 4:
            raise ValueError(f"SPIR-V size is not a nonzero multiple of 4: {name}, {len(data)}")
        if data[:4] != bytes.fromhex("03022307"):
            raise ValueError(f"Bad SPIR-V magic in {name}: {data[:4].hex()}")
        words = struct.unpack("<" + "I" * (len(data) // 4), data)
        with header.open("w", encoding="ascii", newline="\n") as stream:
            stream.write("{\n")
            for offset in range(0, len(words), 8):
                stream.write(", ".join(f"0x{word:08x}" for word in words[offset:offset + 8]))
                stream.write(",\n" if offset + 8 < len(words) else "\n")
            stream.write("}\n")
        entries.append({
            "name": name,
            "source_sha256": sha256(source),
            "spirv_raw_bytes": raw_spv.stat().st_size,
            "spirv_raw_sha256": sha256(raw_spv),
            "spirv_optimized_bytes": len(data),
            "spirv_optimized_sha256": sha256(optimized_spv),
            "word_count": len(words),
            "header_sha256": sha256(header),
            "validated": True,
            "target_environment": "vulkan1.0",
            "optimizer": "spirv-opt -O",
        })
        print(f"OK {name}: {len(words)} words, {len(data)} bytes", flush=True)

    manifest = {
        "reference_commit": "0b764025cf4914678f8f273e51ab919bcf921e09",
        "shader_count": len(entries),
        "glslang": version(args.glslang),
        "spirv_opt": version(args.spirv_opt),
        "spirv_val": version(args.spirv_val),
        "shaders": entries,
    }
    manifest_path = output / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"OK manifest: {manifest_path} ({len(entries)} shaders)", flush=True)

    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"shader generation failed: {error}", file=sys.stderr)
        raise SystemExit(1)
