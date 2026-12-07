"""Additional translation units and installed data for upstream Xt purposes."""
import re


def xt_program_files(source, directory, harness):
    companions = []
    link_options = []
    # mc's >>CFILES are linked into the same test executable. In particular
    # Test12.c enables DEBUG before including Intrinsic.h and Test3.c does not.
    # Let each original source select its header mode before the AVS adapter.
    for match in re.finditer(r"(?m)^>>CFILES[ \t]+(.+)$", source.read_text()):
        for name in match.group(1).split():
            if not re.fullmatch(r"[A-Za-z0-9_]+\.c", name):
                raise ValueError(f"Invalid CFILES entry {name} in {source}")
            text = source.with_name(name).read_text()
            if text.count("#include <XtTest.h>") != 1:
                raise ValueError(f"Unexpected XtTest.h preamble in {name}")
            local = directory / name
            local.write_text(text.replace("#include <XtTest.h>", '#include "xt-intrinsics.h"'))
            companions.append(local)
    if source.stem in {"XtCheckSubclass", "XtAppInitialize", "XtVaAppInitialize",
                       "XtAppError", "XtError", "XtAppErrorMsg", "XtErrorMsg"}:
        # The default fatal handler exits the AVS child (including DEBUG class
        # checks and failed display opens).
        # The parent still has to check the callback or captured diagnostic.
        companions.append(harness / "xt-child-exit.c")
        link_options.append("-Wl,--wrap=exit")
    # These are the fixtures installed by Xt9 and Xt13's upstream build.
    data_name = {"XtFindFile": "data1", "XtResolvePathname": "data1",
                 "XtRemoveInput": "trminput.dat"}.get(source.stem)
    if data_name:
        data = source.with_name(data_name)
        link_options.extend(["--embed-file", f"{data}@/xts-case/{data.name}"])
        companions.append(harness / "xt-case-directory.c")
    return companions, link_options
