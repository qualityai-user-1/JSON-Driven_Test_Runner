
export const PRIORITIES = { P0: 0, P1: 1, P2: 2 };

export class ValidationError extends Error {
}

export const isFailure = (r) => r.status === "failed" || r.status === "error";

export const isFlaky = (r) => r.status === "passed" && r.attempts > 1;

function asObject(value, what) {
    if (typeof value !== "object" || value === null || Array.isArray(value)) {
        throw new ValidationError(`${what} must be an object`);
    }
    return value;
}

export function parseStep(value) {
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

export function parseCase(value) {
    const data = asObject(value, "Test case");
    const { id, name, steps } = data;
    if (typeof id !== "string" || typeof name !== "string") {
        throw new ValidationError("Test case needs a string 'id' and 'name'");
    }
    if (!Array.isArray(steps) || steps.length === 0) {
        throw new ValidationError(`${id}: has no steps`);
    }
    const priority = (data.priority ?? "P1");
    if (!Object.prototype.hasOwnProperty.call(PRIORITIES, priority)) {
        throw new ValidationError(`${id}: unknown priority`);
    }
    const retries = data.retries ?? 0;
    if (!Number.isInteger(retries) || retries < 0) {
        throw new ValidationError(`${id}: retries must be >= 0`);
    }
    return {
        id,
        name,
        steps: steps.map(parseStep),
        priority: priority,
        tags: Array.isArray(data.tags) ? data.tags.map(String) : [],
        retries: retries,
        skip: Boolean(data.skip),
    };
}

export function parseSuite(value) {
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
