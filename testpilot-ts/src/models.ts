export type Status = "passed" | "failed" | "error" | "skipped";

export const PRIORITIES = { P0: 0, P1: 1, P2: 2 } as const;
export type Priority = keyof typeof PRIORITIES;

export class ValidationError extends Error {}

export interface Step {
  action: string;
  args: unknown[];
  saveAs?: string;
}

export interface TestCase {
  id: string;
  name: string;
  steps: Step[];
  priority: Priority;
  tags: string[];
  retries: number;
  skip: boolean;
}

export interface Result {
  caseId: string;
  name: string;
  status: Status;
  durationMs: number;
  attempts: number;
  message: string;
}

export interface Suite {
  name: string;
  cases: TestCase[];
}

export const isFailure = (r: Result): boolean =>
  r.status === "failed" || r.status === "error";

export const isFlaky = (r: Result): boolean =>
  r.status === "passed" && r.attempts > 1;

type Raw = Record<string, unknown>;

function asObject(value: unknown, what: string): Raw {
  if (typeof value !== "object" || value === null || Array.isArray(value)) {
    throw new ValidationError(`${what} must be an object`);
  }
  return value as Raw;
}

export function parseStep(value: unknown): Step {
  const data = asObject(value, "Step");
  if (typeof data.action !== "string") {
    throw new ValidationError("Step needs an 'action'");
  }
  const args = data.args ?? [];
  if (!Array.isArray(args)) {
    throw new ValidationError(`${data.action}: 'args' must be a list`);
  }
  const saveAs = typeof data.save_as === "string" ? data.save_as : undefined;
  return { action: data.action, args, saveAs };
}

export function parseCase(value: unknown): TestCase {
  const data = asObject(value, "Test case");
  const { id, name, steps } = data;
  if (typeof id !== "string" || typeof name !== "string") {
    throw new ValidationError("Test case needs a string 'id' and 'name'");
  }
  if (!Array.isArray(steps) || steps.length === 0) {
    throw new ValidationError(`${id}: has no steps`);
  }
  const priority = (data.priority ?? "P1") as string;
  if (!Object.prototype.hasOwnProperty.call(PRIORITIES, priority)) {
    throw new ValidationError(`${id}: unknown priority`);
  }
  const retries = data.retries ?? 0;
  if (!Number.isInteger(retries) || (retries as number) < 0) {
    throw new ValidationError(`${id}: retries must be >= 0`);
  }
  return {
    id,
    name,
    steps: steps.map(parseStep),
    priority: priority as Priority,
    tags: Array.isArray(data.tags) ? data.tags.map(String) : [],
    retries: retries as number,
    skip: Boolean(data.skip),
  };
}

export function parseSuite(value: unknown): Suite {
  const data = asObject(value, "Suite");
  const raw = Array.isArray(data.cases) ? data.cases : [];
  const cases = raw.map(parseCase);
  if (cases.length === 0) {
    throw new ValidationError("Suite has no test cases");
  }
  const ids = cases.map((c) => c.id);
  const duplicates = ids.filter((id, i) => ids.indexOf(id) !== i);
  if (duplicates.length > 0) {
    throw new ValidationError(`Duplicate case ids: ${duplicates.join(", ")}`);
  }
  const name = typeof data.name === "string" ? data.name : "Unnamed suite";
  return { name, cases };
}
