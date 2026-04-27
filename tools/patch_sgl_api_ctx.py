# -*- coding: utf-8 -*-
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATH = ROOT / "oglx" / "api" / "sgl_api.cpp"

EXCLUDE = {
    "sglCreateContextImpl",
    "sglDestroyContextImpl",
    "sglInitImpl",
    "sglSetCurrentContextImpl",
    "sglGetCurrentContextImpl",
    "sglGetVersionImpl",
    "sglAttachDesktopPresentationImpl",
}


def main() -> None:
    text = PATH.read_text(encoding="utf-8")
    old = '#include "oglx/core/OglxApiBridge.hpp"\n\nextern "C" {'
    new = (
        '#include "oglx/core/OglxApiBridge.hpp"\n\n'
        "namespace {\n"
        "inline sglContext* OglxCurrentCtx() noexcept {\n"
        "    return sglGetCurrentContextImpl();\n"
        "}\n"
        "}\n\n"
        "extern \"C\" {"
    )
    if old not in text:
        raise SystemExit("insertion anchor not found")
    text = text.replace(old, new, 1)

    def repl(m: re.Match[str]) -> str:
        name = m.group(1)
        if name in EXCLUDE:
            return m.group(0)
        return name + "(OglxCurrentCtx(), "

    text = re.sub(r"\b(sgl\w+Impl)\s*\(", repl, text)
    PATH.write_text(text, encoding="utf-8", newline="\n")
    print("OK:", PATH)


if __name__ == "__main__":
    main()
