"""Build X.Org's static Xt Intrinsics library for an Emscripten Xlib client."""
import argparse
import os
from pathlib import Path
import shutil

from build_protocol_client import ROOT, run, unpack


# The public Shell.h exposes SMlib types even when Xt is built without XSMP.
PACKAGES = {
    "libXt-1.3.1": ("lib", "e0a774b33324f4d4c05b199ea45050f87206586d81655f8bef4dba434d931288"),
    "libSM-1.2.6": ("lib", "be7c0abdb15cbfd29ac62573c1c82e877f9d4047ad15321e7ea97d1e43d835be"),
    "libICE-1.1.2": ("lib", "974e4ed414225eb3c716985df9709f4da8d22a67a2890066bc6dfc89ad298625"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--direct", action="store_true",
                        help="compile against the direct libx11wasm Display and event ABI")
    parser.add_argument("--protocol-sdk", type=Path, default=ROOT / "build/protocol-client")
    parser.add_argument("--cache", type=Path, default=ROOT / "build/downloads")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    out = (args.output or ROOT / "build" / ("xt-direct-client" if args.direct else "xt-client")).resolve()
    protocol = args.protocol_sdk.resolve()
    if not (protocol / "include/X11/XlibConf.h").is_file():
        parser.error("build the protocol SDK first or specify --protocol-sdk")
    srcdir = out / "work"
    build = srcdir / ("xt-direct-build" if args.direct else "xt-build")
    include = out / "include"
    lib = out / "lib"
    licenses = out / "licenses"
    for directory in (args.cache, build, include, lib, licenses):
        directory.mkdir(parents=True, exist_ok=True)
    xt, sm, ice = [unpack(name, args.cache, srcdir, PACKAGES) for name in PACKAGES]
    # Upstream's wait implementation always takes drop_lock, including on
    # single-threaded builds. Its declaration and one caller still omit it.
    patches = ROOT / "src/xt-client"
    for patch in ("single-thread-wait.patch", "session-shell.patch", "next-event-wake.patch",
                  "realloc-zero.patch", "grab-any-key.patch"):
        run("patch", "-p1", "-i", patches / patch, cwd=xt)
    for dependency in (sm, ice):
        shutil.copytree(dependency / "include/X11", include / "X11", dirs_exist_ok=True)
    includes = [include]
    if args.direct:
        includes.append(ROOT / "include")
    includes.append(protocol / "include")
    # Configure normally asks pkg-config for the host's SM, ICE and X11. Xt's
    # upstream XT_NO_SM mode uses the public SM types but has no SM transport.
    cppflags = "-DXT_NO_SM -Dpoll=X11WasmClientPoll"
    if args.direct:
        cppflags += " -DX11_WASM_POLLABLE_DISPLAY"
    env = dict(os.environ, CC="emcc", AR="emar", RANLIB="emranlib", NM="emnm",
               LD="wasm-ld", CC_FOR_BUILD=os.environ.get("HOST_CC", "cc"),
               CFLAGS="-O2", CPPFLAGS=cppflags,
               CPPFLAGS_FOR_BUILD="", CFLAGS_FOR_BUILD="-O2", LDFLAGS_FOR_BUILD="",
               XT_CFLAGS=" ".join(f"-I{p}" for p in includes),
               XT_LIBS=" ", ac_cv_func_poll="yes")
    run(xt / "configure", "--host=wasm32-unknown-emscripten", "--disable-shared",
        "--disable-xkb", "--disable-specs", "--disable-unit-tests", "--prefix=/usr",
        env=env, cwd=build)
    run("make", "-j" + str(min(8, os.cpu_count() or 1)), "-C", build / "src", env=env)
    run("make", "-C", build / "include", f"xtincludedir={include}/X11", "install", env=env)
    archive = build / "libXt.a"
    shutil.copy(build / "src/.libs/libXt.a", archive)
    sources = [patches / "signal-wait.c"]
    if args.direct:
        # The protocol SDK already provides this in libxcb.a.
        sources.append(ROOT / "src/protocol-client/poll.c")
    for source in sources:
        obj = build / (source.stem + ".o")
        run("emcc", "-O2", "-c", source, "-o", obj, env=env)
        run("emar", "rcs", archive, obj, env=env)
    for dependency in (xt, sm, ice):
        shutil.copy(dependency / "COPYING", licenses / (dependency.name + "-COPYING"))
    archive.replace(lib / "libXt.a")


if __name__ == "__main__":
    main()
