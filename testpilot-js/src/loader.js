import { readFileSync } from "node:fs";
import { parseSuite, ValidationError } from "./models.js";

export function loadSuite(path) {
    let text;
    try {
        text = readFileSync(path, "utf-8");
    }
    catch {
        throw new ValidationError(`Cannot read suite file: ${path}`);
    }
    let data;
    try {
        data = JSON.parse(text);
    }
    catch (error) {
        throw new ValidationError(`Invalid JSON: ${error.message}`);
    }
    return parseSuite(data);
}
