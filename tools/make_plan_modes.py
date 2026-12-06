"""Hoofdstuk "Modi en opties" van PLAN.md: alle modi per groep, met code, uitleg en alle opties.

    node tools/make_mode_previews.js <ontwerp.txt> modes.json     (namen, uitleg en opties uit web/)
    python tools/make_plan_modes.py modes.json                    -> PLAN.md tussen <!-- plan-modi:begin/end -->
"""
import json, os, re, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
KIND = {"S": "schuif", "A": "aan/uit", "K": "keuze", "C": "kleur", "N": "aantal"}


def mode_keys():
    js = open(os.path.join(ROOT, "web", "blocks.js"), encoding="utf-8").read()
    return re.findall(r'"([^"]+)"', re.search(r"const MODE_KEYS = \[(.*?)\];", js, re.S).group(1))


def opt_text(o):
    name, kind, dflt = o[0].replace("|", "/"), o[1], o[2]
    extra = o[3] if len(o) > 3 else None
    if kind == "S":
        return f"{name} (schuif, standaard {dflt}%)"
    if kind == "A":
        return f"{name} (aan/uit, standaard {'aan' if dflt else 'uit'})"
    if kind == "K" and extra:
        return f"{name}: " + " / ".join(f"**{c}**" if i == dflt else str(c) for i, c in enumerate(extra))
    if kind == "N" and extra:
        return f"{name} (aantal {extra[0]}–{extra[1]}, standaard {dflt})"
    if kind == "C":
        return f"{name} (kleur)"
    return name


def main():
    data = json.load(open(sys.argv[1], encoding="utf-8"))
    keys = mode_keys()
    groups = {}
    for x in data["modes"]:
        groups.setdefault(x.get("group") or "Overig", []).append(x)
    order = sorted(groups, key=lambda g: (g == "Overig", min(x["m"] for x in groups[g])))
    n_opt = sum(1 for x in data["modes"] if x.get("opts"))
    out = ["<!-- plan-modi:begin -->",
           f"Er zijn **{len(data['modes'])} modi** (0–{len(data['modes']) - 1}), in {len(order)} groepen. "
           f"{n_opt} modi hebben eigen opties. Het **ID** gebruik je in de API (`/api/mode?m=ID`), de **code** in de "
           "tekst van een demo (`play <code> <seconden>`). Bij een keuze is de standaardwaarde **vet**. "
           "Dit hoofdstuk wordt gemaakt met `tools/make_plan_modes.py`.", ""]
    for g in order:
        out += [f"### {g}", "", "| ID | Naam | Code | Wat het doet | Opties |", "|---:|---|---|---|---|"]
        for x in groups[g]:
            m = x["m"]
            key = keys[m] if m < len(keys) else ""
            uit = (x["help"] or "").replace("|", "/").strip() or "–"
            opts = "<br>".join(opt_text(o) for o in x.get("opts") or []) or "–"
            out.append(f"| {m} | {x['name'].replace('|', '/')} | `{key}` | {uit} | {opts} |")
        out.append("")
    out.append("<!-- plan-modi:end -->")
    block = "\n".join(out)
    p = os.path.join(ROOT, "PLAN.md")
    s = open(p, encoding="utf-8").read()
    s = re.sub(r"<!-- plan-modi:begin -->.*?<!-- plan-modi:end -->", lambda _: block, s, flags=re.S)
    open(p, "w", encoding="utf-8", newline="\n").write(s)
    print(len(data["modes"]), "modi in", len(order), "groepen ->", p)


if __name__ == "__main__":
    main()
