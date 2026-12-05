"""Run built XTS binaries on DISPLAY and count the test purposes in TET journals."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, required=True, help="upstream xts5/tetexec.cfg.in or configured tetexec.cfg")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--timeout", type=int, default=120, help="maximum seconds per executable")
    parser.add_argument("executables", type=Path, nargs="+", help="XTS executables or suite directories")
    args = parser.parse_args()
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
    executables = []
    for path in args.executables:
        if path.is_dir():
            executables.extend(sorted(p for p in path.iterdir() if p.is_file() and os.access(p, os.X_OK)))
        else:
            executables.append(path)
    if not executables:
        parser.error("No XTS executables found")
    for executable in executables:
        exe = executable.resolve()
        directory = out / exe.parent.name / exe.name
        directory.mkdir(parents=True, exist_ok=True)
        journal = directory / "tet_xres"
        journal.write_text("")
        env = dict(os.environ, TET_CONFIG=str(cfg), TET_RESFILE=str(journal))
        with (directory / "stdout.log").open("w") as fp:
            with subprocess.Popen([str(exe)], env=env, cwd=directory, stdout=fp,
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
        if status not in (0, 1, 77) or not purposes or len(purposes) != expected:
            counts["INCOMPLETE"] += 1
        name = f"{exe.parent.name}/{exe.name}"
        results[name] = {"exit": status, "purposes": purposes}
        totals.update(counts)
        print(name, dict(counts), flush=True)
        (out / "results.json").write_text(json.dumps({"counts": totals, "suites": results}, indent=2) + "\n")
    print("Total", dict(totals))
    return int(any(totals[key] for key in ("FAIL", "UNRESOLVED", "UNINITIATED", "INCOMPLETE", "NORESULT")))


if __name__ == "__main__":
    sys.exit(main())
