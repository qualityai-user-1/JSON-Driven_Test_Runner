//! Actions that test steps can call.
use crate::json::Json;

/// A failed check is different from a broken test.
#[derive(Debug)]
pub enum ActionError {
    Assertion(String),
    Broken(String),
}

use ActionError::{Assertion, Broken};

fn numbers(args: &[Json]) -> Result<Vec<f64>, ActionError> {
    args.iter()
        .map(|a| match a {
            Json::Num(n) => Ok(*n),
            _ => Err(Broken(format!("expected a number, got {a}"))),
        })
        .collect()
}

fn pair(args: &[Json]) -> Result<(&Json, &Json), ActionError> {
    match args {
        [a, b] => Ok((a, b)),
        _ => Err(Broken(format!("expected 2 arguments, got {}", args.len()))),
    }
}

fn number_pair(args: &[Json]) -> Result<(f64, f64), ActionError> {
    pair(args)?;
    let n = numbers(args)?;
    Ok((n[0], n[1]))
}

fn check(ok: bool, message: String) -> Result<Json, ActionError> {
    if ok {
        Ok(Json::Bool(true))
    } else {
        Err(Assertion(message))
    }
}

pub fn run(name: &str, args: &[Json]) -> Result<Json, ActionError> {
    match name {
        "set" => args
            .first()
            .cloned()
            .ok_or_else(|| Broken("set needs 1 argument".into())),
        "add" => Ok(Json::Num(numbers(args)?.iter().sum())),
        "multiply" => Ok(Json::Num(numbers(args)?.iter().product())),
        "divide" => {
            let (a, b) = number_pair(args)?;
            if b == 0.0 {
                return Err(Broken("division by zero".into()));
            }
            Ok(Json::Num(a / b))
        }
        "concat" => Ok(Json::Str(args.iter().map(Json::to_string).collect())),
        "get" => {
            let (object, key) = pair(args)?;
            key.as_str()
                .and_then(|k| object.get(k))
                .cloned()
                .ok_or_else(|| Broken(format!("missing key {key}")))
        }
        "assert_equal" => {
            let (actual, expected) = pair(args)?;
            check(actual == expected, format!("expected {expected}, got {actual}"))
        }
        "assert_contains" => {
            let (container, item) = pair(args)?;
            let found = match (container, item) {
                (Json::Str(c), Json::Str(i)) => c.contains(i.as_str()),
                (Json::Arr(c), _) => c.contains(item),
                _ => return Err(Broken("expected a string or list".into())),
            };
            check(found, format!("{item} not found in {container}"))
        }
        "assert_less" => {
            let (a, b) = number_pair(args)?;
            check(a < b, format!("{a} is not less than {b}"))
        }
        _ => Err(Broken("unknown action".into())),
    }
}
