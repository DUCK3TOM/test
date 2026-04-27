# -*- coding: utf-8 -*-
"""Stage 2: add explicit sglContext* ctx to *Impl bodies; remove currentContext alias."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATH = ROOT / "oglx" / "core" / "OglxSglContext.cpp"

SKIP_FUNCS = {
    "sglCreateContextImpl",
    "sglAttachDesktopPresentationImpl",
    "sglDestroyContextImpl",
    "sglInitImpl",
    "sglSetCurrentContextImpl",
    "sglGetCurrentContextImpl",
    "sglGetVersionImpl",
}


def transform_impl_block(block: str) -> str:
    # 仅匹配“行首”的 Impl 定义，避免匹配函数体/注释中的 sgl*Impl 子串
    pat = re.compile(
        r"(?<=\n)(\s*)(void|bool|uint8_t|int32_t|float|double|std::uint32_t)\s+(sgl\w+Impl)\s*\("
    )
    result = []
    pos = 0
    while pos < len(block):
        m = pat.search(block, pos)
        if not m:
            result.append(block[pos:])
            break
        start = m.start()
        result.append(block[pos:start])
        func_name = m.group(3)
        paren_start = m.end() - 1
        depth = 0
        i = paren_start
        while i < len(block):
            c = block[i]
            if c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
                if depth == 0:
                    close_paren = i
                    break
            i += 1
        else:
            raise ValueError("unclosed paren for " + func_name)
        rest_start = close_paren + 1
        brace_at = block.find("{", rest_start, min(len(block), rest_start + 320))
        if brace_at < 0:
            raise ValueError("expected { after " + func_name)
        rest_start = brace_at
        sig = block[start : close_paren + 1]
        body_start = rest_start
        depth = 0
        i = body_start
        while i < len(block):
            c = block[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    body_end = i + 1
                    break
            i += 1
        else:
            raise ValueError("unclosed body " + func_name)
        body = block[body_start:body_end]
        pos = body_end

        if func_name in SKIP_FUNCS:
            transformed_sig = sig
            transformed_body = body
        else:
            open_idx = sig.index("(")
            inner = sig[open_idx + 1 : -1]
            if inner.strip() == "void":
                new_inner = "sglContext* ctx"
            else:
                new_inner = "sglContext* ctx, " + inner
            transformed_sig = sig[: open_idx + 1] + new_inner + ")"
            transformed_body = body.replace("currentContext", "ctx")

        result.append(transformed_sig)
        result.append(block[close_paren + 1 : body_start])
        result.append(transformed_body)

    return "".join(result)


def main() -> None:
    text = PATH.read_text(encoding="utf-8")

    old_ns = """static sglContext*& currentContext = GetContextRegistry().active;

void SetActiveContext(sglContext* ctx) noexcept {
	currentContext = ctx;
}"""
    new_ns = """// Stage 2: 活跃上下文仅存于 ContextRegistry；核心 Impl 均显式接收 sglContext*。

void SetActiveContext(sglContext* ctx) noexcept {
	GetContextRegistry().active = ctx;
}"""
    if old_ns not in text:
        raise SystemExit("namespace block not found")
    text = text.replace(old_ns, new_ns, 1)

    text = text.replace(
        "if (currentContext == par_s_context) {\n\t\tsglTerminateImpl();\n\t}",
        "if (GetContextRegistry().active == par_s_context) {\n\t\tsglTerminateImpl(par_s_context);\n\t}",
        1,
    )

    i0 = text.find("bool sglInitImpl(")
    i1 = text.find("void sglResetImpl", i0)
    if i0 < 0 or i1 < 0:
        raise SystemExit("sglInitImpl / sglResetImpl boundaries not found")
    init_chunk = text[i0:i1]
    text = text[:i0] + init_chunk.replace("currentContext", "par_s_context") + text[i1:]

    marker = "void sglResetImpl(void)"
    idx = text.find(marker)
    if idx < 0:
        raise SystemExit("sglResetImpl not found")
    # 前导换行，使 (?<=\n) 能匹配到第一个 Impl
    tail = "\n" + text[idx:]
    transformed_tail = transform_impl_block(tail)
    if transformed_tail.startswith("\n"):
        transformed_tail = transformed_tail[1:]

    transformed_tail = re.sub(
        r"sglContext\* sglGetCurrentContextImpl\(void\) \{\s*return currentContext;\s*\}",
        "sglContext* sglGetCurrentContextImpl(void) {\n\treturn GetContextRegistry().active;\n}",
        transformed_tail,
    )
    transformed_tail = transformed_tail.replace(
        "void sglReset_es2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(); }",
        "void sglReset_es2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(ctx); }",
    )
    transformed_tail = transformed_tail.replace(
        "void sglReset_sc2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(); }",
        "void sglReset_sc2Impl(sglContext* ctx) { sglResetOpenGLSettingsImpl(ctx); }",
    )

    text = text[:idx] + transformed_tail

    PATH.write_text(text, encoding="utf-8", newline="\n")
    print("OK:", PATH)


if __name__ == "__main__":
    main()
