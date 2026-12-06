#!/usr/bin/env python3
import argparse
import json
import os
import shutil
import shlex
import subprocess
from pathlib import Path


def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--output",
        default="build/compile_commands.json",
        help="Path to the compile_commands.json file to write.",
    )
    return parser.parse_args()


def ensure_emscripten_sysroot(root: Path, compiler: str) -> Path:
    emcache = root / "build/emscripten/em-cache"
    sysroot = emcache / "sysroot"
    if sysroot.exists():
        return sysroot

    emcache.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "EM_CACHE": str(emcache)}
    subprocess.run(
        [compiler, "-x", "c", "-fsyntax-only", os.devnull],
        cwd=root,
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=False,
    )
    return sysroot


def emscripten_tooling_flags(root: Path, compiler: str) -> list[str]:
    sysroot = ensure_emscripten_sysroot(root, compiler)
    return [
        "--target=wasm32-unknown-emscripten",
        f"--sysroot={sysroot}",
    ]


def compile_entries(
    root: Path, compiler: str, tooling_flags: list[str]
) -> list[dict[str, object]]:
    # Ninja owns the sources, include paths and per-file preprocessor flags.
    # Drop only the shell setup used to create the cache and run emcc.
    database = subprocess.check_output(
        ["ninja", "-t", "compdb", "x11wasm_compile_c", "x11wasm_compile_xcms"],
        cwd=root, text=True,
    )
    entries = json.loads(database)
    for entry in entries:
        command = shlex.split(entry["command"])
        args = [compiler, *tooling_flags, *command[command.index("emcc") + 1:]]
        entry["arguments"] = args
        entry["command"] = shlex.join(args)
    return entries


def write_compile_commands(output: Path, entries: list[dict[str, object]]) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    tmp = output.with_suffix(output.suffix + ".tmp")
    tmp.write_text(json.dumps(entries, indent=2) + "\n")
    os.replace(tmp, output)
    print(f"wrote {output} ({len(entries)} entries)")


def main():
    args = parse_args()
    root = Path.cwd().resolve()
    output = (root / args.output).resolve()
    compiler = shutil.which("emcc") or "emcc"
    tooling_flags = emscripten_tooling_flags(root, compiler)
    entries = compile_entries(root, compiler, tooling_flags)
    write_compile_commands(output, entries)


if __name__ == "__main__":
    main()
