import { parseArgs } from "node:util";
import { loadSuite } from "./loader";
import { isFailure, PRIORITIES, Priority, Suite } from "./models";
import * as reporter from "./reporter";
import { runCases, selectCases } from "./runner";

const USAGE = `Usage:
  testpilot list <suite.json>
  testpilot run <suite.json> [--tag t] [--priority P0|P1|P2]
      [--workers n] [--fail-fast] [--json file] [--html file]`;

function parse(argv: string[]) {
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

type Options = ReturnType<typeof parse>["values"];

function listCases(suite: Suite): void {
  for (const c of suite.cases) {
    console.log(`${c.id}  ${c.priority}  ${c.name}  [${c.tags.join(", ")}]`);
  }
}

async function runSuite(suite: Suite, options: Options): Promise<number> {
  const priority = options.priority;
  if (priority !== undefined &&
      !Object.prototype.hasOwnProperty.call(PRIORITIES, priority)) {
    throw new Error(`Unknown priority: ${priority}`);
  }
  const cases = selectCases(suite, options.tag, priority as Priority);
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
  if (options.json) reporter.writeJson(suite.name, results, options.json);
  if (options.html) reporter.writeHtml(suite.name, results, options.html);
  return results.some(isFailure) ? 1 : 0;
}

export async function main(argv: string[]): Promise<number> {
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
  } catch (error) {
    console.error(`Error: ${(error as Error).message}`);
    return 2;
  }
}
