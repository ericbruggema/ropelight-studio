// Syntaxcontrole van de webapp: `node --check` op web/*.js en op elk inline <script> van web/*.html.
//   node tools/test/check_web.js     (exitcode 1 bij een syntaxfout)
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), {spawnSync} = require("child_process");
const WEB = path.join(__dirname, "..", "..", "web");
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "rl-check-"));
let fail = 0;
const check = (label, file) => {
  const r = spawnSync(process.execPath, ["--check", file], {encoding: "utf8"});
  const ok = r.status === 0;
  if (!ok) fail++;
  console.log(`${ok ? "PASS" : "FAIL"}  ${label}${ok ? "" : "\n" + (r.stderr || "").trim()}`);
};
for (const f of fs.readdirSync(WEB).filter(f => f.endsWith(".js")).sort()) check("web/" + f, path.join(WEB, f));
for (const f of fs.readdirSync(WEB).filter(f => f.endsWith(".html")).sort()) {
  const html = fs.readFileSync(path.join(WEB, f), "utf8");
  const re = /<script(\s[^>]*)?>([\s\S]*?)<\/script>/gi;
  let m, k = 0;
  while ((m = re.exec(html))) {
    if (/\ssrc=/i.test(m[1] || "") || !m[2].trim()) continue;
    const line = html.slice(0, m.index).split("\n").length, out = path.join(tmp, `${f}.${k++}.js`);
    // zelfde regelnummers als in het html-bestand, dan wijst een fout naar de goede regel
    fs.writeFileSync(out, "\n".repeat(line - 1) + m[2]);
    check(`web/${f} inline script (regel ${line})`, out);
  }
}
fs.rmSync(tmp, {recursive: true, force: true});
console.log(fail ? `${fail} FAIL` : "alles in orde");
process.exit(fail ? 1 : 0);
