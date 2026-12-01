// Gedeelde hulpjes voor de tests: de simulatie (web/sim.js + web/sim.wasm) laden, fixtures lezen,
// tijd laten lopen en PASS/FAIL bijhouden. Gebruikt door tools/test_all.js.
"use strict";
const fs = require("fs"), path = require("path"), vm = require("vm");

const ROOT = path.join(__dirname, "..", "..");
const FIX = path.join(__dirname, "fixtures");
const fixture = f => fs.readFileSync(path.join(FIX, f), "utf8");

let Sim = null;
async function loadSim() {
  if (Sim) return Sim;
  globalThis.window = globalThis;
  vm.runInThisContext(fs.readFileSync(path.join(ROOT, "web", "sim.js"), "utf8"), {filename: "web/sim.js"});
  Sim = globalThis.Sim;
  await Sim.load(fs.readFileSync(process.env.SIM_WASM || path.join(ROOT, "web", "sim.wasm")));
  return Sim;
}

// Ontwerp openen (profiel + back-up); gooit bij een fout. Helderheid vol zodat "zwart" echt zwart is.
function open(profile, backup) {
  const o = Sim.open(fixture(profile), backup ? fixture(backup) : "");
  if (o.error) throw new Error(`${profile}: ${o.error}`);
  Sim.set({bright: 255, speed: 100});
  return o;
}

const STEP = 40;
// secs seconden laten lopen; cb(px, tMs) per beeld (optioneel)
function run(secs, cb) {
  let px;
  for (let t = 0; t < secs * 1000; t += STEP) { px = Sim.frame(STEP); if (cb) cb(px, t); }
  return px;
}
const req = (m, u, body, form) => Sim.request(m, u, body, form);
const post = (u, body, form) => req("POST", u, body, form);
const get = u => req("GET", u);
const status = () => Sim.status();
const sum = px => { let s = 0; for (let i = 0; i < px.length; i++) s += px[i]; return s; };
const hash = px => Buffer.from(px).toString("base64");

// ---- resultaten
const results = [];
let group = "";
function setGroup(g) { group = g; console.log("\n== " + g); }
function check(name, ok, reason) {
  results.push({group, name, ok: !!ok, reason: reason || ""});
  console.log(`${ok ? "PASS" : "FAIL"}  ${name}${reason ? "  -- " + reason : ""}`);
  return !!ok;
}
function skip(name, reason) {
  results.push({group, name, ok: true, skipped: true, reason});
  console.log(`SKIP  ${name}  -- ${reason}`);
}
// Eén test die mag gooien (ook async): een exceptie telt als FAIL met de melding
async function guard(name, fn) {
  try { return await fn(); } catch (e) { check(name, false, "exception: " + (e && e.message || e)); return undefined; }
}

module.exports = {ROOT, FIX, fixture, loadSim, open, run, req, post, get, status, sum, hash, results, setGroup, check, skip, guard,
  get Sim() { return Sim; }};
