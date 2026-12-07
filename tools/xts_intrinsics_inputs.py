"""Adapt repeated C test fixtures in the pinned Xt chapters before running mc."""
import re


# These older callbacks record evidence and return to an Xt fatal-error call.
# Give control back to the original assertion after that call via setjmp.
# Other error handlers already exit their AVS child.
ERROR_CALLS = {
    "XtUnmanageChild": "XtUnmanageChild",
    "XtUnmanageChildren": "XtUnmanageChildren",
    "XtCallbackPopdown": "XtCallCallbacks",
    "XtMenuPopdown": "XtAppMainLoop",
    "XtMakeGeometryRequest": "XtMakeGeometryRequest",
    "XtRemoveEventHandler": "XtRemoveEventHandler",
    "XtRemoveRawEventHandler": "XtRemoveRawEventHandler",
    "XtNew": "XtNew",
    "XtNewString": "XtNewString",
    "XtAppError": "XtAppError",
    "XtAppErrorMsg": "XtAppErrorMsg",
    "XtAppSetErrorHandler": "XtAppError",
    "XtAppSetErrorMsgHandler": "XtAppErrorMsg",
    "XtError": "XtError",
    "XtErrorMsg": "XtErrorMsg",
    "XtSetErrorHandler": "XtError",
    "XtSetErrorMsgHandler": "XtErrorMsg",
}

SET_HANDLER = re.compile(r'Xt(?:App)?SetError(?:Msg)?Handler\([^\n;]*?\b(Xt\w+)\);')


def correct_xt_source(source, directory):
    original = source.read_text()
    # AVS repeats its private SquareCell class in multiple test programs.
    # GetCopyGC takes the base Xt Widget, including in this SetValues method.
    text = original.replace("GetCopyGC(newcw);", "GetCopyGC((Widget)newcw);")
    # Companion C files may refer to callbacks defined by the main .m input.
    handlers = set(SET_HANDLER.findall(text)) if source.suffix == ".m" else set()
    guarded = False
    for handler in sorted(handlers):
        definition = re.compile(r'(\bvoid\s+)' + handler +
                                r'\s*\(([^)]*)\)\s*([^{}]+)\n\{(.*?)\n\}', re.DOTALL)
        match = definition.search(text)
        if not match:
            raise ValueError(f"{source}: missing definition of {handler}")
        names = [arg.strip() for arg in match[2].split(",")]
        types = ["String"] if len(names) == 1 else ["String"] * 4 + ["String *", "Cardinal *"]
        if len(names) != len(types) or not all(name.isidentifier() for name in names):
            raise ValueError(f"{source}: unknown Xt error-handler signature: {handler}")
        # Check the original declarations as well as the callback arity. The
        # AVS fixtures use both a single grouped declaration and separate ones.
        declarations = {}
        for statement in match[3].strip().rstrip(";").split(";"):
            ctype, variables = statement.strip().split(None, 1)
            for variable in variables.split(","):
                pointer = variable.strip().startswith("*")
                name = variable.strip().lstrip("*").strip()
                declarations[name] = ctype + (" *" if pointer else "")
        if declarations != dict(zip(names, types)):
            raise ValueError(f"{source}: unexpected argument types for {handler}")
        args = ", ".join(ctype + ("" if ctype.endswith("*") else " ") + name
                         for ctype, name in zip(types, names))
        body = match[4]
        if "exit(" not in body:
            if source.stem not in ERROR_CALLS:
                raise ValueError(f"{source}: unchecked return from fatal callback {handler}")
            body += "\n\txts_resume_after_xt_error();"
            guarded = True
        replacement = f"void _X_NORETURN {handler}({args})\n{{{body}\n}}"
        text = text[:match.start()] + replacement + text[match.end():]

    if guarded:
        text = text.replace(">>EXTERN\n", '>>EXTERN\n#include "xt-fatal-handler.h"\n', 1)
        # Instrument only the Xt call exercised by a purpose that installed our
        # handler. Errors during unrelated setup must still fail that purpose.
        parts = text.split(">>ASSERTION")
        for index in range(1, len(parts)):
            heading, marker, code = parts[index].partition(">>CODE")
            binding = SET_HANDLER.search(code)
            if not binding:
                continue
            pattern = (r'(?m)^([ \t]*)((?:\w+[ \t]*=[ \t]*)?' + ERROR_CALLS[source.stem] +
                       r'\([^;]*?\));')
            tail = re.sub(pattern, r'\1XTS_CATCH_XT_ERROR(\2);', code[binding.end():])
            parts[index] = heading + marker + code[:binding.end()] + tail
        text = ">>ASSERTION".join(parts)

    if text == original:
        return source
    output = directory / "inputs" / source.name
    output.parent.mkdir(exist_ok=True)
    output.write_text(text)
    return output
