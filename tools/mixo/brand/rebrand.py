#!/usr/bin/env python3
"""Puts the app's own name in place of the upstream brand, in every text a person can read.

Run it from the root of the repository after merging from upstream:

    python3 tools/mixo/brand/rebrand.py            change the files
    python3 tools/mixo/brand/rebrand.py --check    only list what would change

It touches string literals in the code and the texts of the translations. It leaves alone what is not text:
copyright headers, module and file names, and the identifiers that saved projects and plug-ins depend on.
"""
import pathlib
import re
import subprocess
import sys

NAME = "mixo"
# In a literal, "\\nAudacity" has a letter before the name, though the text has not
START = r"(?:(?<![A-Za-z])|(?<=\\n)|(?<=\\t))"
BRAND = re.compile(START + "Audacity")

# Identifiers that look like text. (file, literal), or (None, literal) for any file
KEEP = {
    ("src/effects/effects_base/internal/effectsutils.cpp", "Audacity"),
    ("src/effects/effects_base/internal/au3/au3effectsutils.cpp", "Audacity"),
    ("src/effects/nyquist/nyquistprompt/nyquistprompteffect.cpp", "Audacity"),
    ("au3/libraries/au3-effects/Effect.cpp", "Audacity"),
    ("au3/libraries/au3-nyquist-effects/NyquistBase.cpp", "Audacity"),
    ("au3/libraries/au3-files/FileNames.cpp", "Audacity"),
}
KEEP_LIKE = re.compile(
    r"^Audacity[./]\w"            # QML modules and paths
    r"|(^|/)(qml|qt/qml)/Audacity/"
    r"|^Software\\\\"             # registry keys of others
    r"|HKEY_"
    r"|Audacity[A-Z]"             # identifiers, such as the head of a project file
)
SKIP = re.compile(r"/tests?/|DevTools|lib-src|/thirdparty/|/stubs/|/testing/|^au3/(src|crashreports|locale|tests|plug-ins)/")


def rename(text, source=None):
    """`source` is the English text, when `text` is a translation of it."""
    english = source if source is not None else text
    if "Audacity 2.3.0 or before" in english or "Audacity version 1.0" in english:
        return text  # a fact about another program
    if "Audacity 3 project" in english or "Audacity 3 files" in english:
        text = re.sub(r"\bAudacity[ \u00a0-]?3", "AUP3", text)
    if "Audacity 4 files" in english:
        text = re.sub(r"\bAudacity[ \u00a0-]?4", "AUP4", text)
    text = re.sub(r"\b(A|a)n Audacity\b", rf"\1 {NAME}", text) if source is None else text
    text = re.sub(r"\b(A|a)n AUP", r"\1n AUP", text)
    text = re.sub(r"\n[^\n]*forum\.audacityteam\.org[^\n]*", "", text)
    text = re.sub(START + r"Audacity(®|[ \u00a0]4\b)?", NAME, text)
    return text


LITERAL = re.compile(r'"(?:[^"\\\n]|\\.)*"')
COMMENT = re.compile(r"^\s*(//|\*|/\*|#\s*include|import )")


def code(path):
    raw = path.read_bytes()
    try:
        text = raw.decode("utf8")
    except UnicodeDecodeError:
        return None, None

    def literal(m):
        body = m[0][1:-1]
        if not BRAND.search(body) or KEEP_LIKE.search(body):
            return m[0]
        if (str(path), body) in KEEP or (None, body) in KEEP or "qmlRegister" in line:
            return m[0]
        return '"' + rename(body) + '"'

    out = []
    for line in text.split("\n"):
        out.append(line if COMMENT.match(line) or not BRAND.search(line) else LITERAL.sub(literal, line))
    return text, "\n".join(out)


MESSAGE = re.compile(r"<message[ >].*?</message>", re.S)
SOURCE = re.compile(r"(<source>)(.*?)(</source>)", re.S)
TRANSLATION = re.compile(r"(<translation[^>]*>)(.*?)(</translation>)", re.S)


def translation(path):
    text = path.read_bytes().decode("utf8")

    def message(m):
        if not BRAND.search(m[0]):
            return m[0]
        source = SOURCE.search(m[0])
        english = source[2] if source else ""
        s = SOURCE.sub(lambda x: x[1] + rename(x[2]) + x[3], m[0])
        return TRANSLATION.sub(lambda x: x[1] + rename(x[2], english) + x[3], s)

    return text, MESSAGE.sub(message, text)


def main():
    check = "--check" in sys.argv
    names = subprocess.check_output(["git", "ls-files", "src", "au3", "muse/framework", "share"], text=True).split("\n")
    changed = 0
    for name in names:
        path = pathlib.Path(name)
        if not name or SKIP.search(name) or not path.is_file():
            continue
        if path.suffix in (".cpp", ".h", ".mm", ".qml", ".js"):
            before, after = code(path)
        elif path.suffix == ".ts":
            before, after = translation(path)
        else:
            continue
        if before == after:
            continue
        changed += 1
        print(name)
        if not check:
            path.write_bytes(after.encode("utf8"))
    print(f"{changed} files")


if __name__ == "__main__":
    main()
