# Third-Party Notices

Original x11.wasm implementation, browser JavaScript, build files, and tests
are licensed under the MIT License in `LICENSE`. The upstream materials below
retain their own copyright notices and license terms. The root MIT license
does not replace those terms. Paths in this document refer to the source
repository.

## X Color Management System

`src/libX11/xcms/` and `include/X11/Xcms.h` are adapted from X.Org libX11 1.8.14.
The Tektronix and Open Group notices are retained in the sources and in
`LICENSES/X11.txt`. The browser port uses local colormap resources and the
public Xlib color calls for server-dependent operations.

## X11 wire format

`include/X11/Xmd.h`, `Xproto.h`, and `Xprotostr.h` are from X.Org xorgproto
2026.1. The original copyright and permission notices are in the headers and
in `LICENSES/X11.txt`. The X.Org XTEST protocol headers `xtestproto.h` and
`xtestconst.h` retain their Open Group notices as well.

The SHAPE public C header in `include/X11/extensions/shape.h` is from X.Org
libXext 1.3.5. The SHAPE constants and wire structures in `shapeconst.h` and
`shapeproto.h` are from xorgproto 2024.1. The Open Group permission notices
are retained in these headers.

## Arc rasterization

`src/libX11/browser/ArcWide.c` and `ArcThin.c` adapt the machine-independent
`miarc.c`, `mifillarc.h`, `mizerarc.c`, and `mizerarc.h` from X.Org
xserver 21.1.16. The Open Group and Digital Equipment Corporation notices
are reproduced in `LICENSES/X11.txt`. The source archive is available
from [X.Org](https://www.x.org/releases/individual/xserver/xorg-server-21.1.16.tar.xz).

## X11 Public Headers

The public headers under `include/X11/` include X11 material also distributed
by Tcl/Tk in `xlib/X11/`:

<https://github.com/tcltk/tk/tree/d4e3ca45e8bb1c6c5c01f66a196ccb7610409a7c/xlib/X11>

Existing copyright and permission notices are preserved in the headers and
reproduced in `LICENSES/X11.txt`, identified by source file. These include
notices from The Open Group, Digital Equipment Corporation, Oracle, Apollo
Computer, and Hewlett-Packard. Some include restrictions on using the
copyright holders' names in advertising or promotion; they are not all
identical to the root MIT license.

The browser compatibility headers and extensions added by this project do not
remove or replace upstream notices in the files they extend.

The X Input headers are distributed by X.Org. `XInput.h` comes from
libXi 1.8, and `XI.h` and `XIproto.h` match xorgproto 2024.1. Their Open
Group and Hewlett-Packard notices are preserved in each header and in
`LICENSES/X11.txt`.

## Generated Tables

`src/libX11/tables/KeySyms.inc` contains names and numeric values from the
bundled X11 keysym headers. All 2,297 entries correspond to definitions in
those headers. The applicable header notices are included in
`LICENSES/X11.txt`; conversion to a generated C table does not replace them.

`src/libX11/tables/XColors.inc` contains the normalized RGB table distributed
with Tk as `xlib/rgb.txt`:

<https://github.com/tcltk/tk/blob/d4e3ca45e8bb1c6c5c01f66a196ccb7610409a7c/xlib/rgb.txt>

All 665 normalized names and RGB values match that source. The Tk file records
its changes relative to the X.Org RGB table. Its introductory comments are
reproduced in `LICENSES/X11.txt`, together with the X.Org `rgb` source package's
`COPYING` notices from <https://www.x.org/releases/individual/app/rgb-1.1.0.tar.xz>.
Tk's distribution terms are reproduced verbatim in `LICENSES/Tk.txt`. The
upstream notices and Tk terms are retained for this generated table; it is not
represented as original MIT-licensed project data.

## Window Manager Icons

`js/browser/dom/manager-icons.js` bundles only the `x`, `minus`, `square`, and
`copy` SVG geometry from Lucide, pinned to commit
`02eb9161b57917ccaa262f1bf070507cddde3b08`:

<https://github.com/lucide-icons/lucide/tree/02eb9161b57917ccaa262f1bf070507cddde3b08/icons>

Lucide's ISC license and the Feather-derived icons' MIT notice are reproduced
verbatim in `LICENSES/Lucide.txt`. The icons are bundled locally; no CDN or
runtime download is required.

## Buffered client SDK

The optional SDK builds X.Org libX11, libxcb, xcb-proto, xorgproto and
xtrans from the source archives pinned in `tools/build_protocol_client.py`.
Their license notices are copied to `build/protocol-client/licenses/`.
The core packet layouts follow the X11 protocol and the xcb-proto
`xproto.xml` definitions.

## Xt Intrinsics SDK

The optional client toolkit builds X.Org libXt and ships the SM and ICE
headers included by its public Shell header. `tools/build_xt.py` pins
the source archives. Both Xt SDK variants include the three upstream
COPYING files in their `licenses/` directories.

## Redistribution

Keep the existing notices in source distributions. When distributing the
archive, JavaScript bundles, or a linked WebAssembly application, include
`LICENSE`, this document, and the complete `LICENSES/` directory in the
accompanying license materials. The `x11wasm`, `x11wasm_lib`, and `x11wasm_js`
build targets collect these next to the archive and JS build directory;
`browser` also collects them in `build/browser/`.

`ninja -f build.ninja x11wasm_licenses` collects the notices without requiring
the Emscripten compiler.
