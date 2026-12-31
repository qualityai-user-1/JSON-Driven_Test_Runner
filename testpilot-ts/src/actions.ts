import { isDeepStrictEqual } from "node:util";

export type Action = (...args: any[]) => unknown;

export const actions = new Map<string, Action>();

export class AssertionFailure extends Error {}

export function register(name: string, fn: Action): void {
  if (actions.has(name)) {
    throw new Error(`Action already registered: ${name}`);
  }
  actions.set(name, fn);
}

function check(condition: boolean, message: string): true {
  if (!condition) throw new AssertionFailure(message);
  return true;
}

const show = (value: unknown): string => JSON.stringify(value);

register("set", (value) => value);

register("add", (...numbers: number[]) =>
  numbers.reduce((sum, n) => sum + n, 0));

register("multiply", (...numbers: number[]) =>
  numbers.reduce((product, n) => product * n, 1));

register("divide", (a: number, b: number) => {
  if (b === 0) throw new RangeError("division by zero");
  return a / b;
});

register("concat", (...parts: unknown[]) => parts.join(""));

register("upper", (text: string) => text.toUpperCase());

register("length", (value: string | unknown[]) => value.length);

register("get", (object: Record<string, unknown>, key: string) => {
  if (!Object.prototype.hasOwnProperty.call(object, key)) {
    throw new Error(`missing key ${key}`);
  }
  return object[key];
});

register("assert_equal", (actual, expected) =>
  check(isDeepStrictEqual(actual, expected),
    `expected ${show(expected)}, got ${show(actual)}`));

register("assert_contains", (container: string | unknown[], item: any) =>
  check(container.includes(item),
    `${show(item)} not found in ${show(container)}`));

register("assert_less", (actual: number, limit: number) =>
  check(actual < limit, `${actual} is not less than ${limit}`));

register("assert_type", (value, typeName: string) =>
  check(typeof value === typeName,
    `expected ${typeName}, got ${typeof value}`));
