"""Veilige, kleine minifier voor web/embed.py (pure Python, geen dependencies).

JS:   commentaar weg, inspringing en spaties weg; een regelovergang blijft een regelovergang
      (ASI blijft dus werken). Strings, template literals en regex-literals blijven byte voor byte gelijk.
CSS:  in <style>: /* */ commentaar, inspringing en lege regels weg.
HTML: <!-- --> weg, inspringing en lege regels weg; tags/attributen en <pre>/<textarea> ongemoeid.

    from minify import minify_html, minify_js, js_tokens
"""
import re

# na deze punctuators begint een '/' een regex (anders: deling)
_RE_PUNCT = set("(,=:[!&|?{};+-*%<>~^")
_RE_WORDS = {"return", "typeof", "case", "do", "else", "new", "delete", "void", "in", "of",
             "instanceof", "yield", "await", "throw"}
# langste eerst: '++'/'--' moeten als één token gelden (a++ / 2 is een deling)
_PUNCTS = sorted(""">>>= ... === !== **= <<= >>= >>> &&= ||= ??= => == != <= >= && || ?? ?. ++ -- += -= *= /= %=
                 &= |= ^= ** << >>""".split(), key=len, reverse=True)
# twee tekens die niet tegen elkaar mogen als er eerst witruimte tussen zat
_GLUE = {("+", "+"), ("-", "-"), ("/", "/"), ("/", "*"), ("<", "!"), ("-", ">")}


def _is_id(c):
    return c.isalnum() or c in "_$\\#" or ord(c) > 127


class JSError(Exception):
    pass


def _scan_string(s, i):
    q, n = s[i], len(s)
    i += 1
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
            continue
        if c == q:
            return i + 1
        if c == "\n":
            raise JSError(f"onafgesloten string op {i}")
        i += 1
    raise JSError("onafgesloten string")


def _scan_template(s, i):
    """s[i] == '`'; geeft de index na de afsluitende backtick (met geneste ${ ... })."""
    n = len(s)
    i += 1
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
        elif c == "`":
            return i + 1
        elif c == "$" and s.startswith("${", i):
            i = _scan_code(s, i + 2, until_brace=True)
        else:
            i += 1
    raise JSError("onafgesloten template")


def _scan_regex(s, i):
    n, cls = len(s), False
    i += 1
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
            continue
        if c == "\n":
            raise JSError(f"onafgesloten regex op {i}")
        if cls:
            if c == "]":
                cls = False
        elif c == "[":
            cls = True
        elif c == "/":
            i += 1
            while i < n and _is_id(s[i]):     # vlaggen
                i += 1
            return i
        i += 1
    raise JSError("onafgesloten regex")


def _lex(s, i=0, until_brace=False):
    """Tokens als (soort, tekst). Soorten: ws (bevat_nl in tekst), com, str, tpl, re, id, num, p.
    until_brace: stop bij de } die een ${ ... } afsluit (geeft dan ('end', index))."""
    n, depth, prev = len(s), 0, None     # prev = laatste significante token
    while i < n:
        c = s[i]
        if c in " \t\r\n\f\v\u00a0\ufeff\u2028\u2029":
            j = i
            while j < n and s[j] in " \t\r\n\f\v\u00a0\ufeff\u2028\u2029":
                j += 1
            yield ("ws", s[i:j])
            i = j
            continue
        if s.startswith("//", i):
            j = s.find("\n", i)
            j = n if j < 0 else j
            yield ("com", s[i:j])
            i = j
            continue
        if s.startswith("/*", i):
            j = s.find("*/", i + 2)
            if j < 0:
                raise JSError("onafgesloten commentaar")
            yield ("com", s[i:j + 2])
            i = j + 2
            continue
        if c in "'\"":
            j = _scan_string(s, i)
            tok = ("str", s[i:j])
        elif c == "`":
            j = _scan_template(s, i)
            tok = ("tpl", s[i:j])
        elif c == "/":
            if prev is None or (prev[0] == "p" and prev[1] not in ("++", "--") and prev[1][-1] in _RE_PUNCT) \
                    or (prev[0] == "id" and prev[1] in _RE_WORDS):
                j = _scan_regex(s, i)
                tok = ("re", s[i:j])
            else:
                j = i + 2 if s.startswith("/=", i) else i + 1
                tok = ("p", s[i:j])
        elif c.isdigit() or (c == "." and i + 1 < n and s[i + 1].isdigit()):
            j = i + 1
            while j < n and (s[j].isalnum() or s[j] in "._" or (s[j] in "+-" and s[j - 1] in "eE"
                                                                 and not s[i:j].lower().startswith("0x"))):
                j += 1
            tok = ("num", s[i:j])
        elif _is_id(c):
            j = i + 1
            while j < n and _is_id(s[j]):
                j += 1
            tok = ("id", s[i:j])
        else:
            for p in _PUNCTS:
                if s.startswith(p, i):
                    j = i + len(p)
                    break
            else:
                j = i + 1
            tok = ("p", s[i:j])
            if until_brace:
                if tok[1] == "{":
                    depth += 1
                elif tok[1] == "}":
                    if depth == 0:
                        yield ("end", j)
                        return
                    depth -= 1
        yield tok
        prev = tok
        i = j
    if until_brace:
        raise JSError("onafgesloten ${")


def _scan_code(s, i, until_brace):
    for tok in _lex(s, i, until_brace):
        if tok[0] == "end":
            return tok[1]
    return len(s)


def js_tokens(src):
    """Alle significante tokens (geen witruimte/commentaar)."""
    return [t for t in _lex(src) if t[0] not in ("ws", "com")]


def js_literals(src):
    """Strings, templates en regexen: moeten na minify byte-identiek zijn."""
    return [t[1] for t in _lex(src) if t[0] in ("str", "tpl", "re")]


def minify_js(src):
    out, prev, gap, nl = [], None, False, False
    for kind, text in _lex(src):
        if kind in ("ws", "com"):
            gap = True
            if "\n" in text or "\u2028" in text or "\u2029" in text:
                nl = True
            continue
        if prev is not None and gap:
            a, b = prev[1][-1], text[0]
            if nl:
                out.append("\n")
            elif (_is_id(a) and _is_id(b)) or (a, b) in _GLUE \
                    or (prev[0] == "num" and b == ".") or (prev[0] == "re" and _is_id(b)):
                out.append(" ")
        out.append(text)
        prev, gap, nl = (kind, text), False, False
    return "".join(out) + ("\n" if src.endswith("\n") else "")


def minify_css(css):
    out, i, n = [], 0, len(css)
    while i < n:
        c = css[i]
        if c in "'\"":
            j = i + 1
            while j < n and css[j] != c:
                j += 2 if css[j] == "\\" else 1
            out.append(css[i:j + 1])
            i = j + 1
        elif css.startswith("/*", i):
            j = css.find("*/", i + 2)
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    lines = (ln.strip() for ln in "".join(out).split("\n"))
    return "\n".join(ln for ln in lines if ln)


def _strip_text(t):
    """Tekst tussen tags: inspringing, staartspaties en lege regels weg (een \\n blijft witruimte)."""
    if "\n" not in t:
        return t
    parts = t.split("\n")
    first, last = parts[0].rstrip(), parts[-1].lstrip()
    body = [p for p in [first] + [m.strip() for m in parts[1:-1]] + [last] if p]
    if not body:                        # alleen witruimte: één \n laten staan (telt tussen inline elementen)
        return "\n"
    return ("" if first else "\n") + "\n".join(body) + ("" if last else "\n")


_TAG_RE = re.compile(r"<(/?)([a-zA-Z][a-zA-Z0-9-]*)")
_RAW = ("script", "style", "textarea", "pre")


def _tag_end(h, i):
    """Index na de '>' van de tag die op i begint (quotes in attributen gerespecteerd)."""
    n, q = len(h), None
    while i < n:
        c = h[i]
        if q:
            if c == q:
                q = None
        elif c in "'\"":
            q = c
        elif c == ">":
            return i + 1
        i += 1
    return n


def minify_html(h, js=minify_js, css=minify_css):
    out, text, i, n = [], [], 0, len(h)

    def flush():
        if text:
            out.append(_strip_text("".join(text)))
            text.clear()

    while i < n:
        if h.startswith("<!--", i):
            j = h.find("-->", i + 4)
            i = n if j < 0 else j + 3
            continue
        m = _TAG_RE.match(h, i) if h[i] == "<" else None
        if not m:
            text.append(h[i])
            i += 1
            continue
        flush()
        j = _tag_end(h, i)
        tag, name = h[i:j], m.group(2).lower()
        out.append(tag)
        i = j
        if m.group(1) or name not in _RAW:
            continue
        k = h.lower().find(f"</{name}", i)
        k = n if k < 0 else k
        body = h[i:k]
        if name == "script" and body.strip():
            typ = re.search(r"""\stype\s*=\s*["']?([^"'\s>]+)""", tag, re.I)
            if not typ or typ.group(1).lower() in ("text/javascript", "module", "application/javascript"):
                body = js(body)
        elif name == "style":
            body = css(body)
        out.append(body)
        i = k
    flush()
    return "".join(out)
