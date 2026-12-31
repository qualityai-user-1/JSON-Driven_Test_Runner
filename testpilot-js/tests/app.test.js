import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { loadSuite } from "../src/loader.js";
import assert from "node:assert/strict";
import { test } from "node:test";
import { register } from "../src/actions.js";
import { parseCase, parseSuite, ValidationError } from "../src/models.js";
import { summarize, writeHtml } from "../src/reporter.js";
import { runCase, runCases } from "../src/runner.js";

const pass = { action: "assert_equal", args: [1, 1] };
const crash = { action: "divide", args: [1, 0] };

const make = (id = "T1", steps = [pass], extra = {}) => ({ id, name: id, steps, ...extra });

const run = (steps, extra = {}) => runCase(parseCase(make("T1", steps, extra)));

test("passing case", async () => {
    assert.equal((await run([pass])).status, "passed");
});

test("failing assertion", async () => {
    const result = await run([{ action: "assert_equal", args: [1, 2] }]);
    assert.equal(result.status, "failed");
});

test("unknown action", async () => {
    assert.equal((await run([{ action: "nope" }])).status, "error");
});

test("undefined variable", async () => {
    const result = await run([{ action: "set", args: ["$missing"] }]);
    assert.match(result.message, /undefined/);
});

test("retry marks flaky", async () => {
    let calls = 0;
    register("flaky", () => {
        if (++calls === 1)
            throw new Error("first call fails");
    });
    const result = await run([{ action: "flaky" }], { retries: 2 });
    assert.equal(result.status, "passed");
    assert.equal(result.attempts, 2);
});

test("fail-fast skips the rest", async () => {
    const suite = parseSuite({ cases: [make("A", [crash]), make("B")] });
    const results = await runCases(suite.cases, { failFast: true });
    assert.equal(results[1].status, "skipped");
    assert.equal(summarize(results).error, 1);
});

test("duplicate ids are rejected", () => {
    assert.throws(() => parseSuite({ cases: [make(), make()] }), ValidationError);
});

test("loads a suite file and escapes HTML in the report", async () => {
    const folder = mkdtempSync(join(tmpdir(), "testpilot-"));
    try {
        const source = join(folder, "suite.json");
        writeFileSync(source, JSON.stringify({ cases: [make("<x>")] }));
        const suite = loadSuite(source);
        const report = join(folder, "out", "report.html");
        writeHtml(suite.name, await runCases(suite.cases), report);
        assert.match(readFileSync(report, "utf-8"), /&lt;x&gt;/);
    } finally {
        rmSync(folder, { recursive: true, force: true });
    }
});
