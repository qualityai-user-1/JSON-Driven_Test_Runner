import { actions, AssertionFailure } from "./actions";
import {
  isFailure, PRIORITIES, Priority, Result, Status, Suite, TestCase,
} from "./models";

export interface RunnerOptions {
  workers?: number;
  failFast?: boolean;
  onResult?: (result: Result) => void;
}

interface Outcome {
  status: Status;
  message: string;
}

export function selectCases(
  suite: Suite, tags: string[] = [], maxPriority?: Priority,
): TestCase[] {
  return suite.cases
    .filter((c) => tags.length === 0 || c.tags.some((t) => tags.includes(t)))
    .filter((c) => maxPriority === undefined ||
      PRIORITIES[c.priority] <= PRIORITIES[maxPriority])
    .sort((a, b) => PRIORITIES[a.priority] - PRIORITIES[b.priority] ||
      a.id.localeCompare(b.id));
}

function resolve(value: unknown, context: Map<string, unknown>): unknown {
  if (typeof value === "string" && value.startsWith("$")) {
    const name = value.slice(1);
    if (!context.has(name)) throw new Error(`undefined variable ${value}`);
    return context.get(name);
  }
  if (Array.isArray(value)) return value.map((v) => resolve(v, context));
  if (value && typeof value === "object") {
    return Object.fromEntries(
      Object.entries(value).map(([k, v]) => [k, resolve(v, context)]));
  }
  return value;
}

async function attempt(testCase: TestCase): Promise<Outcome> {
  const context = new Map<string, unknown>();
  for (const [index, step] of testCase.steps.entries()) {
    const where = `step ${index + 1} (${step.action})`;
    const fn = actions.get(step.action);
    if (!fn) return { status: "error", message: `${where}: unknown action` };
    try {
      const args = step.args.map((a) => resolve(a, context));
      const value = await fn(...args);
      if (step.saveAs) context.set(step.saveAs, value);
    } catch (error) {
      const status = error instanceof AssertionFailure ? "failed" : "error";
      const text = error instanceof Error ? error.message : String(error);
      return { status, message: `${where}: ${text}` };
    }
  }
  return { status: "passed", message: "" };
}

function skipped(testCase: TestCase, message: string): Result {
  return {
    caseId: testCase.id, name: testCase.name, status: "skipped",
    durationMs: 0, attempts: 0, message,
  };
}

export async function runCase(testCase: TestCase): Promise<Result> {
  if (testCase.skip) return skipped(testCase, "marked skip");
  const start = performance.now();
  let attempts = 0;
  let outcome: Outcome;
  do {
    attempts += 1;
    outcome = await attempt(testCase);
  } while (outcome.status !== "passed" && attempts <= testCase.retries);
  return {
    caseId: testCase.id,
    name: testCase.name,
    durationMs: Number((performance.now() - start).toFixed(3)),
    attempts,
    ...outcome,
  };
}

export async function runCases(
  cases: TestCase[], options: RunnerOptions = {},
): Promise<Result[]> {
  const { workers = 1, failFast = false, onResult } = options;
  if (!Number.isInteger(workers) || workers < 1) {
    throw new Error("workers must be at least 1");
  }
  const results: Result[] = new Array(cases.length);
  let next = 0;
  let stopped = false;

  // Workers are concurrent async loops, which helps I/O-bound actions.
  async function worker(): Promise<void> {
    while (next < cases.length) {
      const index = next++;
      const result = stopped
        ? skipped(cases[index], "fail-fast")
        : await runCase(cases[index]);
      results[index] = result;
      if (failFast && isFailure(result)) stopped = true;
    }
  }

  const size = failFast ? 1 : workers;
  await Promise.all(Array.from({ length: size }, worker));
  if (onResult) results.forEach(onResult);
  return results;
}
