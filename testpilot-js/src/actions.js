import { isDeepStrictEqual } from "node:util";

export const actions = new Map();

export class AssertionFailure extends Error {
}

export function register(name, fn) {
    if (actions.has(name)) {
        throw new Error(`Action already registered: ${name}`);
    }
    actions.set(name, fn);
}

function check(condition, message) {
    if (!condition)
        throw new AssertionFailure(message);
    return true;
}

const show = (value) => JSON.stringify(value);

register("set", (value) => value);

register("add", (...numbers) => numbers.reduce((sum, n) => sum + n, 0));

register("multiply", (...numbers) => numbers.reduce((product, n) => product * n, 1));

register("divide", (a, b) => {
    if (b === 0)
        throw new RangeError("division by zero");
    return a / b;
});

register("concat", (...parts) => parts.join(""));

register("upper", (text) => text.toUpperCase());

register("length", (value) => value.length);

register("get", (object, key) => {
    if (!Object.prototype.hasOwnProperty.call(object, key)) {
        throw new Error(`missing key ${key}`);
    }
    return object[key];
});

register("assert_equal", (actual, expected) => check(isDeepStrictEqual(actual, expected), `expected ${show(expected)}, got ${show(actual)}`));

register("assert_contains", (container, item) => check(container.includes(item), `${show(item)} not found in ${show(container)}`));

register("assert_less", (actual, limit) => check(actual < limit, `${actual} is not less than ${limit}`));

register("assert_type", (value, typeName) => check(typeof value === typeName, `expected ${typeName}, got ${typeof value}`));
