"""Run built XTS binaries on DISPLAY and count the test purposes in TET journals."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys


def test_plan(parser, args):
    paths = list(args.executables)
    selections = list(args.tp)
    if args.baseline:
        source, build = (path / "xts5" for path in args.baseline)
        proto = sorted((source / "Xproto").glob("p*.m"))
        if not proto:
            parser.error(f"no Xproto test sources found under {source}")
        paths.extend(build / "Xproto" / case.stem for case in proto)
        paths.extend(build / name for name in (
            "Xlib5/XGetGeometry", "Xlib6/XCreatePixmap", "Xlib12/XFlush",
            "Xlib12/XSync", "Xlib12/XEventsQueued", "Xlib12/XPending",
        ))
        for name, purposes in {
            "Xlib4/XMapWindow": "1",
            "Xlib4/XMoveWindow": "1",
            "Xlib4/XRestackWindows": "1",
            "Xlib5/XChangeProperty": "1,2,3,4,5",
            "Xlib5/XConvertSelection": "1,2",
            "Xlib5/XDeleteProperty": "1,2",
            "Xlib5/XGetWindowAttributes": "1",
            "Xlib5/XGetWindowProperty": "1,2,3,4,5,6,7",
            "Xlib5/XQueryTree": "1",
            "Xlib5/XRotateWindowProperties": "1,2",
            "Xlib5/XSetSelectionOwner": "1,2",
            "Xlib5/XTranslateCoordinates": "1,3,4",
            "Xlib7/XAllocNamedColor": "1,2",
            "Xlib7/XLookupColor": "1,2",
            "Xlib8/XSetClipRectangles": "1",
            "Xlib8/XSetForeground": "1",
            "Xlib8/XSetFunction": "1",
            "Xlib8/XSetPlaneMask": "1",
            "Xlib9/XClearArea": "1,6,8",
            "Xlib9/XClearWindow": "1,4",
            "Xlib9/XCopyArea": "1,2",
            "Xlib9/XGetImage": "1,2",
            "Xlib9/XListFonts": "1,2",
            "Xlib9/XPutImage": "1",
            "Xlib9/XQueryFont": "1,2",
            "Xlib10/XReparentWindow": "1",
            "Xlib11/ConfigureNotify": "1",
            "Xlib11/ConfigureRequest": "1",
            "Xlib11/CreateNotify": "1",
            "Xlib11/DestroyNotify": "1,2",
            "Xlib11/FocusIn": "1",
            "Xlib11/FocusOut": "1,2",
            "Xlib11/GraphicsExpose": "1",
            "Xlib11/GravityNotify": "1,2",
            "Xlib11/MapRequest": "1",
            "Xlib11/PropertyNotify": "1",
            "Xlib11/ReparentNotify": "1,2",
            "Xlib11/ResizeRequest": "1",
            "Xlib11/UnmapNotify": "1,2",
            "Xlib12/XSendEvent": "1,6,7,8,16",
        }.items():
            selections.append((build / name, purposes))
        if args.config is None:
            args.config = source / "tetexec.cfg.in"
    if args.config is None:
        parser.error("--config is required without --baseline")

    tests = {}
    for path in paths:
        if path.is_dir():
            binaries = sorted(p for p in path.iterdir() if p.is_file() and os.access(p, os.X_OK))
            if not binaries:
                parser.error(f"no XTS executables in {path}")
            tests.update((p.resolve(), None) for p in binaries)
        else:
            tests[path.resolve()] = None
    for path, selector in selections:
        if not re.fullmatch(r"[1-9][0-9]*(?:,[1-9][0-9]*)*", selector):
            parser.error(f"expected comma-separated positive TP numbers, got {selector!r}")
        selected = tests.setdefault(Path(path).resolve(), set())
        if selected is not None:
            selected.update(selector.split(","))

    if not tests:
        parser.error("no XTS tests selected")
    names = set()
    for exe in tests:
        if not exe.is_file() or not os.access(exe, os.X_OK):
            parser.error(f"missing or non-executable XTS binary: {exe}")
        name = (exe.parent.name, exe.name)
        if name in names:
            parser.error(f"multiple executables would write the same journal: {exe.parent.name}/{exe.name}")
        names.add(name)
    return tests


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, help="upstream xts5/tetexec.cfg.in or configured tetexec.cfg")
    parser.add_argument("--baseline", type=Path, nargs=2, metavar=("XTS_SRC", "XTS_BUILD"),
                        help="run the Xproto and Xlib regression baseline")
    parser.add_argument("--tp", action="append", nargs=2, default=[], metavar=("EXECUTABLE", "N[,N...]"),
                        help="run selected test purposes from an XTS executable (repeatable)")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--timeout", type=int, default=120, help="maximum seconds per executable")
    parser.add_argument("executables", type=Path, nargs="*", help="XTS executables or suite directories to run in full")
    args = parser.parse_args()
    tests = test_plan(parser, args)
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    config = args.config.read_text()
    for key, value in {"DISPLAY": os.environ["DISPLAY"], "XT_VISUAL_CLASSES": "TrueColor(24)",
                       "XT_ALT_SCREEN": "UNSUPPORTED", "XT_FONTPATH": "/browser/fonts", "XT_EXTENSIONS": "No"}.items():
        config = re.sub(rf"^{key}=.*\n?", "", config, flags=re.MULTILINE)
        config += f"\n{key}={value}\n"
    cfg = out / "tetexec.cfg"
    cfg.write_text(config)
    results = {}
    totals = Counter()
    source = args.baseline[0] / "xts5" if args.baseline else args.config.parent
    for exe, selected in tests.items():
        command = [str(exe)]
        if selected:
            command.append(",".join(sorted(selected, key=int)))
        directory = out / exe.parent.name / exe.name
        directory.mkdir(parents=True, exist_ok=True)
        # Pixel-validation binaries look up their upstream reference images in cwd.
        for fixture in (source / exe.parent.name / exe.name).glob("a*.dat"):
            target = directory / fixture.name
            if target.resolve() != fixture.resolve():
                shutil.copyfile(fixture, target)
        journal = directory / "tet_xres"
        journal.write_text("")
        env = dict(os.environ, TET_CONFIG=str(cfg), TET_RESFILE=str(journal))
        with (directory / "stdout.log").open("w") as fp:
            with subprocess.Popen(command, env=env, cwd=directory, stdout=fp,
                                  stderr=subprocess.STDOUT, start_new_session=True) as process:
                try:
                    status = process.wait(timeout=args.timeout)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    status = "timeout"
        purposes = {}
        expected = None
        for line in journal.read_text(errors="replace").splitlines():
            fields = line.split("|", 2)
            if len(fields) == 3 and fields[0] == "15":
                expected = int(fields[1].split()[-1])
            if len(fields) == 3 and fields[0] == "220":
                purposes[fields[1].split()[1]] = fields[2]
        counts = Counter(purposes.values())
        if (status not in (0, 1, 77) or not purposes or len(purposes) != expected
                or (selected is not None and selected != purposes.keys())):
            counts["INCOMPLETE"] += 1
        name = f"{exe.parent.name}/{exe.name}"
        results[name] = {"exit": status, "purposes": purposes}
        if selected:
            results[name]["selected"] = sorted(selected, key=int)
        totals.update(counts)
        print(name, dict(counts), flush=True)
        (out / "results.json").write_text(json.dumps({"counts": totals, "suites": results}, indent=2) + "\n")
    print("Total", dict(totals))
    return int(any(totals[key] for key in ("FAIL", "UNRESOLVED", "UNINITIATED", "INCOMPLETE", "NORESULT")))


if __name__ == "__main__":
    sys.exit(main())
