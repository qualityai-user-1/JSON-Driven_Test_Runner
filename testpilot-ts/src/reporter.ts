import { mkdirSync, writeFileSync } from "node:fs";
import { dirname } from "node:path";
import { isFailure, isFlaky, Result, Status } from "./models";

const ICONS: Record<Status, string> = {
  passed: "PASS", failed: "FAIL", error: "ERR ", skipped: "SKIP",
};

export function summarize(results: Result[]) {
  const count = (s: Status) => results.filter((r) => r.status === s).length;
  const executed = results.length - count("skipped");
  const rate = executed ? (count("passed") / executed) * 100 : 0;
  return {
    total: results.length,
    passed: count("passed"),
    failed: count("failed"),
    error: count("error"),
    skipped: count("skipped"),
    flaky: results.filter(isFlaky).length,
    passRate: Number(rate.toFixed(1)),
    durationMs: Number(
      results.reduce((sum, r) => sum + r.durationMs, 0).toFixed(3)),
  };
}

export function printResult(result: Result): void {
  let line = `[${ICONS[result.status]}] ${result.caseId}  ${result.name}`;
  if (isFlaky(result)) line += `  (flaky, ${result.attempts} attempts)`;
  console.log(line);
  if (result.message && isFailure(result)) {
    console.log(`       ${result.message}`);
  }
}

export function printSummary(results: Result[]): void {
  console.log("-".repeat(50));
  for (const [key, value] of Object.entries(summarize(results))) {
    console.log(`${key.padEnd(12)} ${value}`);
  }
}

function save(path: string, content: string): void {
  mkdirSync(dirname(path), { recursive: true });
  writeFileSync(path, content, "utf-8");
}

export function writeJson(
  suiteName: string, results: Result[], path: string,
): void {
  const payload = {
    suite: suiteName, summary: summarize(results), results,
  };
  save(path, JSON.stringify(payload, null, 2));
}

const escapeHtml = (value: unknown): string =>
  String(value)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");

export function writeHtml(
  suiteName: string, results: Result[], path: string,
): void {
  const rows = results.map((r) => {
    const cells = [r.caseId, r.name, r.status, r.attempts,
      r.durationMs, r.message];
    const tds = cells.map((c) => `<td>${escapeHtml(c)}</td>`).join("");
    return `<tr class="${r.status}">${tds}</tr>`;
  }).join("\n");
  const cards = Object.entries(summarize(results))
    .map(([k, v]) => `${k}: ${v}`).join(" | ");
  const title = escapeHtml(suiteName);
  save(path, `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>${title} - TestPilot report</title>
<style>
  body { font-family: sans-serif; margin: 2rem; }
  table { border-collapse: collapse; width: 100%; }
  th, td { border: 1px solid #ccc; padding: 6px 10px; text-align: left; }
  .passed { background: #e6f6e6; color: #111; }
  .failed { background: #fde8e8; color: #111; }
  .error { background: #fff0d6; color: #111; }
  .skipped { background: #eee; color: #111; }
</style>
</head>
<body>
<h1>${title}</h1>
<p>${cards}</p>
<table>
<tr><th>ID</th><th>Name</th><th>Status</th><th>Attempts</th>
<th>ms</th><th>Message</th></tr>
${rows}
</table>
</body>
</html>
`);
}
