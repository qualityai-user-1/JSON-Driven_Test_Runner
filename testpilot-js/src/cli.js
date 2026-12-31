import { parseArgs } from "node:util";
import { loadSuite } from "./loader.js";
import { isFailure, PRIORITIES } from "./models.js";
import * as reporter from "./reporter.js";
import { runCases, selectCases } from "./runner.js";

const USAGE = `Usage:
  testpilot list <suite.json>
  testpilot run <suite.json> [--tag t] [--priority P0|P1|P2]
      [--workers n] [--fail-fast] [--json file] [--html file]`;

function parse(argv) {
    return parseArgs({
        args: argv,
        allowPositionals: true,
        options: {
            tag: { type: "string", multiple: true },
            priority: { type: "string" },
            workers: { type: "string", default: "1" },
            "fail-fast": { type: "boolean", default: false },
            json: { type: "string" },
            html: { type: "string" },
        },
    });
}

function listCases(suite) {
    for (const c of suite.cases) {
        console.log(`${c.id}  ${c.priority}  ${c.name}  [${c.tags.join(", ")}]`);
    }
}

async function runSuite(suite, options) {
    const priority = options.priority;
    if (priority !== undefined &&
        !Object.prototype.hasOwnProperty.call(PRIORITIES, priority)) {
        throw new Error(`Unknown priority: ${priority}`);
    }
    const cases = selectCases(suite, options.tag, priority);
    if (cases.length === 0) {
        console.log("No test cases match the filters.");
        return 2;
    }
    const results = await runCases(cases, {
        workers: Number(options.workers),
        failFast: options["fail-fast"],
        onResult: reporter.printResult,
    });
    reporter.printSummary(results);
    if (options.json)
        reporter.writeJson(suite.name, results, options.json);
    if (options.html)
        reporter.writeHtml(suite.name, results, options.html);
    return results.some(isFailure) ? 1 : 0;
}

export async function main(argv) {
    try {
        const { values, positionals } = parse(argv);
        const [command, path] = positionals;
        if (!path || (command !== "run" && command !== "list")) {
            console.error(USAGE);
            return 2;
        }
        const suite = loadSuite(path);
        if (command === "list") {
            listCases(suite);
            return 0;
        }
        return await runSuite(suite, values);
    }
    catch (error) {
        console.error(`Error: ${error.message}`);
        return 2;
    }
}
