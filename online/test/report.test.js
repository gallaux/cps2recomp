// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// POST /v1/report: how a match connected, cleaned to its known words, counted by the stats.

import assert from "node:assert/strict";
import test from "node:test";
import worker, { cleanReport, cleanTrouble, Stats, troubledMatches, troubleWhy } from "../src/index.js";

test("a report keeps only its known words, and no digits in the router's answer", () => {
  const r = cleanReport({ game: "sf2hf", version: "2.4.0", role: "join", os: "windows", strict: 1, stun: true, forward: "failed",
    forwardWhy: "no answer from 198.51.100.1", relay: "ready", name: "Kevin", address: "198.51.100.2:5000",
    links: [{ way: "relay-here", peer: "internet", told: false, directHeard: true, ms: 3120, address: "x" }] });
  assert.deepEqual(r, { game: "sf2hf", version: "2.4.0", role: "join", os: "windows", strict: 1, stun: true, six: false, forward: "failed",
    forwardWhy: "no answer from ...", relay: "ready", links: [{ way: "relay-here", peer: "internet", told: false, directHeard: true, ms: 3120, offRelayMs: 0 }] });
  assert.equal(cleanReport({ links: [] }), null);
  assert.equal(cleanReport({ links: [{ way: "sideways" }] }).links[0].way, "?");
});

test("the route hands the stats the report with the network's country and owner", async () => {
  const sent = [];
  const env = { STATS: { idFromName: () => "all", get: () => ({ fetch: async (url, init) => { sent.push({ url, body: JSON.parse(init.body) }); return Response.json({}); } }) } };
  const waits = [];
  const request = new Request("https://service/v1/report", { method: "POST", body: JSON.stringify({ game: "ssf2t", role: "host", links: [{ way: "direct", peer: "lan" }] }) });
  Object.defineProperty(request, "cf", { value: { country: "US", asOrganization: "Example Fiber" } });
  const answer = await worker.fetch(request, env, { waitUntil: (p) => waits.push(p) });
  assert.equal(answer.status, 200);
  await Promise.all(waits);
  assert.equal(sent.length, 1);
  assert.equal(sent[0].url, "https://stats/connected");
  assert.equal(sent[0].body.country, "US");
  assert.equal(sent[0].body.network, "Example Fiber");
  assert.equal(sent[0].body.links[0].way, "direct");
});

const side = (more) => ({ game: "sf2hf", version: "2.9.0", role: "host", os: "windows", strict: 0, stun: true, forward: "none", relay: "ready", match: 77, part: 1,
  seconds: 30, relayedMs: 20000, addresses: [1, 1, 0, 0], heldBy: [0, 0, 0, 0, 0], links: [{ way: "relay-here", peer: "internet" }], ...more });

test("a troubled match's report keeps its numbers and nothing else", () => {
  const r = cleanTrouble(side({ waitedMs: 812.4, held: -3, heldBy: "x", name: "Kevin", address: "198.51.100.2:5000", match: 4294967295 }));
  assert.equal(r.waitedMs, 812);
  assert.equal(r.held, 0);
  assert.equal(r.match, 4294967295);
  assert.deepEqual(r.heldBy, [0, 0, 0, 0, 0]);
  assert.ok(!JSON.stringify(r).includes("Kevin") && !JSON.stringify(r).includes("198.51"));
  assert.equal(cleanTrouble({ links: [] }), null);
});

test("the two sides together say why", () => {
  const why = (a, b) => troubleWhy([cleanTrouble(side(a)), cleanTrouble(side({ role: "join", ...b }))]).join("; ");
  assert.match(why({ relay: "only" }, {}), /chose Relay only/);
  assert.match(why({ strict: 1 }, { strict: 1 }), /both routers strict/);
  assert.match(why({ links: [{ way: "relay-here", directHeard: true }] }, {}), /a side heard the direct way/);
  const direct = { relayedMs: 0, links: [{ way: "direct" }] };
  assert.match(why(direct, { ...direct, held: 3, heldMs: 900, heldBy: [3, 0, 0, 0, 0], padsLost: 1 }), /^the join's computer held up 3 times, 900 ms, mostly by events and controllers; the join's controller went 1 times$/);
  assert.equal(why({ ...direct, waitedMs: 700 }, direct), "packets late or lost on the way");
});

test("the stats keep each side's last report of a match, put together on the page", async () => {
  const kept = new Map();
  const stats = new Stats({ storage: { get: async (k) => structuredClone(kept.get(k)), put: async (k, v) => void kept.set(k, structuredClone(v)) } }, {});
  const tell = (more) => stats.fetch(new Request("https://stats/trouble", { method: "POST", body: JSON.stringify(cleanTrouble(side(more))) }));
  await tell({});
  await tell({ role: "join" });
  await tell({ part: 2, seconds: 150 });
  await tell({ match: 78 });
  const { troubles } = await (await stats.fetch(new Request("https://stats/report"))).json();
  assert.equal(troubles.length, 3);
  const matches = troubledMatches(troubles);
  assert.deepEqual(matches.map((m) => m.length), [1, 2]);
  assert.ok(matches[1].some((s) => s.seconds === 150));
});
