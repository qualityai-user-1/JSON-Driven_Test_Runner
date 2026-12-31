import { readFileSync } from "node:fs";
import { parseSuite, Suite, ValidationError } from "./models";

export function loadSuite(path: string): Suite {
  let text: string;
  try {
    text = readFileSync(path, "utf-8");
  } catch {
    throw new ValidationError(`Cannot read suite file: ${path}`);
  }
  let data: unknown;
  try {
    data = JSON.parse(text);
  } catch (error) {
    throw new ValidationError(`Invalid JSON: ${(error as Error).message}`);
  }
  return parseSuite(data);
}
