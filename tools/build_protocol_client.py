"""Cross-build the upstream buffered Xlib and XCB clients for the browser."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
from tempfile import NamedTemporaryFile
from urllib.request import urlopen

ROOT = Path(__file__).resolve().parents[1]
PACKAGES = {
    "libX11-1.8.14": ("lib", "bbc78c46217174655c2b32b138ad119f3ac15f50808b4d0b3a2677a4b1afc950"),
    "libxcb-1.17.0": ("xcb", "599ebf9996710fea71622e6e184f3a8ad5b43d0e5fa8c4e407123c88a59a6d55"),
    "xcb-proto-1.17.0": ("xcb", "2c1bacd2110f4799f74de6ebb714b94cf6f80fb112316b1219480fd22562148c"),
    "xorgproto-2024.1": ("proto", "372225fd40815b8423547f5d890c5debc72e88b91088fbfb13158c20495ccb59"),
    "xtrans-1.5.2": ("lib", "5c5cbfe34764a9131d048f03c31c19e57fb4c682d67713eab6a65541b4dff86c"),
}


def run(*args, **kwargs):
    subprocess.run([str(arg) for arg in args], check=True, **kwargs)


def unpack(name, cache, work, packages=PACKAGES):
    category, checksum = packages[name]
    archive = cache / (name + ".tar.xz")
    if not archive.exists():
        prefix = ("https://xcb.freedesktop.org/dist/" if category == "xcb" else
                  f"https://www.x.org/releases/individual/{category}/")
        with urlopen(prefix + archive.name) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != checksum:
            raise ValueError(f"Checksum mismatch for {archive.name}")
        # Different SDK targets can populate the shared download cache in parallel.
        with NamedTemporaryFile(dir=cache, delete=False) as download:
            download.write(data)
        Path(download.name).replace(archive)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != checksum:
        raise ValueError(f"Checksum mismatch for {archive}")
    with tarfile.open(archive) as tar:
        tar.extractall(work)
    return work / name


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/protocol-client")
    parser.add_argument("--cache", type=Path, default=ROOT / "build/downloads")
    args = parser.parse_args()
    out = args.output.resolve()
    work = out / "work"
    include = out / "include"
    lib = out / "lib"
    xcb_build = work / "xcb-build"
    x11_build = work / "x11-build"
    for path in (args.cache, xcb_build, x11_build, include / "xcb", lib):
        path.mkdir(parents=True, exist_ok=True)
    x11, xcb, proto, xorg, xtrans = [unpack(name, args.cache, work) for name in PACKAGES]
    shutil.copytree(xorg / "include/X11", include / "X11", dirs_exist_ok=True)
    xpoll = include / "X11/Xpoll.h"
    xpoll.write_text(xpoll.with_suffix(".h.in").read_text().replace("@USE_FDS_BITS@", "fds_bits"))
    transport = include / "X11/Xtrans"
    transport.mkdir(exist_ok=True)
    for path in [*xtrans.glob("*.h"), *xtrans.glob("*.c")]:
        shutil.copy(path, transport)
    for name in ("xproto", "bigreq", "xc_misc"):
        run(sys.executable, xcb / "src/c_client.py", "-c", "libxcb", "-l", "XCB",
            "-s", "3", "-p", proto, proto / f"src/{name}.xml", cwd=xcb_build)
    for path in (xcb / "src/xcb.h", xcb / "src/xcbext.h", *xcb_build.glob("*.h")):
        shutil.copy(path, include / "xcb")
    port = ROOT / "src/protocol-client"
    sources = [xcb / f"src/xcb_{unit}.c" for unit in ("conn", "out", "in", "ext", "xid", "list")]
    # In the pinned xcb_util.c, xcb_popcount, xcb_sumof and xcb_parse_display
    # precede the socket transport. display.c supplies the browser connection API.
    util = (xcb / "src/xcb_util.c").read_text()
    helpers, boundary, _ = util.partition("\nstatic int _xcb_open_tcp(")
    if not boundary:
        raise ValueError("Unknown xcb_util.c layout: could not separate the socket transport")
    xcb_util = xcb_build / "xcb_util.c"
    xcb_util.write_text(helpers)
    sources.append(xcb_util)
    sources += [xcb_build / f"{unit}.c" for unit in ("xproto", "bigreq", "xc_misc")]
    sources += [port / "poll.c", port / "display.c"]
    flags = ["-O2", "-DUSE_POLL=1", "-DXCB_QUEUE_BUFFER_SIZE=16384", "-I" + str(include / "xcb"),
             "-I" + str(xcb / "src"), "-I" + str(xcb_build)]
    def compile_unit(source):
        obj = xcb_build / (source.stem + ".o")
        extra = []
        if source.stem in ("xcb_conn", "xcb_in"):
            extra = ["-include", port / "io.h"]
        run("emcc", *flags, *extra, "-c", source, "-o", obj)
        return obj
    jobs = min(os.cpu_count() or 2, 8)
    with ThreadPoolExecutor(jobs) as pool:
        objects = list(pool.map(compile_unit, sources))
    run("emar", "rcs", lib / "libxcb.a", *objects)
    env = dict(os.environ, CC="emcc", AR="emar", RANLIB="emranlib", NM="emnm",
               LD="wasm-ld",
               CC_FOR_BUILD=os.environ.get("HOST_CC", "cc"), CFLAGS="-O2", CPPFLAGS="-include sys/ioctl.h",
               X11_CFLAGS="-I" + str(include), X11_LIBS=f"-L{lib} -lxcb")
    run(x11 / "configure", "--host=wasm32-unknown-emscripten", "--disable-shared",
        "--disable-xthreads", "--disable-xf86bigfont", "--disable-loadable-xcursor",
        "--disable-specs", "--disable-xkb", "--disable-composecache",
        f"--with-keysymdefdir={include}/X11", f"--prefix={out}", env=env, cwd=x11_build)
    for subdir in ("include", "modules", "src"):
        run("make", "-j" + str(jobs), "-C", x11_build / subdir, env=env)
    run("make", "-C", x11_build / "include", "install", env=env)
    shutil.copy(x11_build / "src/.libs/libX11.a", lib)
    notices = out / "licenses"
    notices.mkdir(exist_ok=True)
    for package in (x11, xcb, proto, xorg, xtrans):
        for license_file in package.glob("COPYING*"):
            shutil.copy(license_file, notices / (package.name + "-" + license_file.name))


if __name__ == "__main__":
    main()
