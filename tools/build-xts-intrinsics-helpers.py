"""Build the pinned XTS Athena, Xmu and Xt test fixtures for direct Wasm Xlib."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xts-src", type=Path, required=True)
    parser.add_argument("--xt-sdk", type=Path, required=True)
    parser.add_argument("--library-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--protocol-include", type=Path, required=True,
                        help="X.Org platform headers from the Wasm protocol SDK")
    parser.add_argument("--xlib-include", type=Path, default=ROOT / "include")
    args = parser.parse_args()
    suite = args.xts_src.resolve() / "xts5"
    if not (args.xt_sdk / "include/X11/Intrinsic.h").is_file():
        parser.error("--xt-sdk must contain the direct Xt SDK")
    destination = args.output.resolve()
    destination.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, EM_CACHE=str(args.library_dir.resolve() / "em-cache"))
    flags = ["-std=gnu11", "-O1", "-Wno-deprecated-non-prototype", "-Wno-implicit-int",
             "-DTET_LITE", "-D_CONST_X_STRING", "-DXT_X_RELEASE=6",
             "-I", args.xlib_include, "-I", args.xt_sdk / "include",
             "-I", suite / "include", "-I", args.xts_src / "include",
             "-I", args.protocol_include]
    with TemporaryDirectory(dir=destination) as tmp:
        work = Path(tmp)

        def compile_source(source):
            obj = work / f"{source.parent.name}-{source.stem}.o"
            extra = ["-Dexit=xts_avs_exit"] if source.parent.name == "libXtTest" else []
            if source.parent.name == "libXtTest" and source.name == "event.c":
                # AVS uses System V semaphore sets for its eight counted events.
                source = ROOT / "test/xts-widgets/events.c"
            elif source.parent.name == "libXtTest" and source.name == "avs_func.c":
                # mem_limit observes allocation failures without touching the memory.
                extra.extend(["-fno-builtin-malloc", "-fno-builtin-free"])
            elif source.name == "AvsWid.c":
                corrected = work / source.name
                subprocess.run(["patch", "-s", "-F", "0", "-o", corrected, source,
                                ROOT / "tools/xts-inputs/AvsWid.c.patch"], check=True)
                source = corrected
            elif source.name == "StrToCurs.c":
                # Prototypes omitted by the historical K&R converter.
                extra = ["-include", "stdlib.h", "-include", "X11/Xlib.h",
                         "-include", "X11/Xmu/CurUtil.h"]
            elif source.name in ("avs_hier.c", "avs_hierd.c"):
                # The AVS registers a three-argument Xt callback as a four-
                # argument event handler. Preserve the callback data on Wasm.
                text = source.read_text()
                cast = "(XtEventHandler)DestroyTree"
                if text.count(cast) != (3 if source.name == "avs_hier.c" else 1):
                    raise ValueError(f"Unexpected DestroyTree event registrations in {source}")
                source = work / source.name
                source.write_text(text.replace(cast, "destroy_tree_event"))
                extra += ["-include", ROOT / "test/xts-widgets/destroy-tree-event.h"]
            elif source.name == "Simple.c":
                # Match the callback's Boolean return type in SimpleP.h.
                text = source.read_text()
                for declaration in ("static int ChangeSensitive(Widget);",
                                    "static int\nChangeSensitive(Widget w)"):
                    if text.count(declaration) != 1:
                        raise ValueError(f"Unexpected XTS declaration: {declaration}")
                    text = text.replace(declaration, declaration.replace("int", "Boolean", 1))
                source = work / "Simple.c"
                source.write_text(text)
            subprocess.run(["emcc", *flags, *extra, "-c", source, "-o", obj], env=env, check=True)
            return obj

        sources = []
        for name in ("libXtaw", "libXtmu", "libXtTest"):
            group = sorted((suite / "src" / name).glob("*.c"))
            if not group:
                parser.error(f"Missing XTS sources in {name}")
            sources.extend(group)
        # The widget catalog pulls in Tree, whose gravity converter lives in
        # the system Xmu. Neither the catalog nor Tree is used by any Xt TP.
        sources = [src for src in sources if src.name not in ("AllWidgets.c", "Tree.c")]
        with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
            objects = list(pool.map(compile_source, sources))
        archive = work / "xts-intrinsics.a"
        subprocess.run(["emar", "rcs", archive, *objects], env=env, check=True)
        archive.replace(destination / archive.name)


if __name__ == "__main__":
    main()
