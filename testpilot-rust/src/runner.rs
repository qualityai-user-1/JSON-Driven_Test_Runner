//! Executes test cases with variables, retries and filtering.
use crate::actions::{self, ActionError};
use crate::json::Json;
use crate::models::{Status, Suite, TestCase, TestResult};
use std::collections::HashMap;
use std::time::Instant;

type Vars = HashMap<String, Json>;

/// Returns matching cases, highest priority first.
pub fn select<'a>(suite: &'a Suite, tags: &[String], max: u8) -> Vec<&'a TestCase> {
    let mut cases: Vec<&TestCase> = suite
        .cases
        .iter()
        .filter(|c| tags.is_empty() || c.tags.iter().any(|t| tags.contains(t)))
        .filter(|c| c.priority <= max)
        .collect();
    cases.sort_by(|a, b| (a.priority, &a.id).cmp(&(b.priority, &b.id)));
    cases
}

fn resolve(value: &Json, vars: &Vars) -> Result<Json, ActionError> {
    Ok(match value {
        Json::Str(s) if s.starts_with('$') => vars
            .get(&s[1..])
            .cloned()
            .ok_or_else(|| ActionError::Broken(format!("undefined variable {s}")))?,
        Json::Arr(items) => Json::Arr(
            items
                .iter()
                .map(|v| resolve(v, vars))
                .collect::<Result<_, _>>()?,
        ),
        Json::Obj(map) => Json::Obj(
            map.iter()
                .map(|(k, v)| Ok((k.clone(), resolve(v, vars)?)))
                .collect::<Result<_, ActionError>>()?,
        ),
        other => other.clone(),
    })
}

fn attempt(case: &TestCase) -> (Status, String) {
    let mut vars = Vars::new();
    for (index, step) in case.steps.iter().enumerate() {
        let outcome = step
            .args
            .iter()
            .map(|a| resolve(a, &vars))
            .collect::<Result<Vec<_>, _>>()
            .and_then(|args| actions::run(&step.action, &args));
        match outcome {
            Ok(value) => {
                if let Some(name) = &step.save_as {
                    vars.insert(name.clone(), value);
                }
            }
            Err(error) => {
                let (status, why) = match error {
                    ActionError::Assertion(why) => (Status::Failed, why),
                    ActionError::Broken(why) => (Status::Error, why),
                };
                let number = index + 1;
                return (status, format!("step {number} ({}): {why}", step.action));
            }
        }
    }
    (Status::Passed, String::new())
}

fn skipped(case: &TestCase, why: &str) -> TestResult {
    TestResult {
        case_id: case.id.clone(),
        name: case.name.clone(),
        status: Status::Skipped,
        attempts: 0,
        duration_ms: 0.0,
        message: why.into(),
    }
}

pub fn run_case(case: &TestCase) -> TestResult {
    if case.skip {
        return skipped(case, "marked skip");
    }
    let start = Instant::now();
    let mut result = skipped(case, "");
    loop {
        result.attempts += 1;
        (result.status, result.message) = attempt(case);
        if result.status == Status::Passed || result.attempts > case.retries {
            break;
        }
    }
    result.duration_ms = start.elapsed().as_secs_f64() * 1000.0;
    result
}

pub fn run_cases(cases: &[&TestCase], fail_fast: bool) -> Vec<TestResult> {
    let mut stopped = false;
    cases
        .iter()
        .map(|case| {
            if stopped {
                return skipped(case, "fail-fast");
            }
            let result = run_case(case);
            stopped = fail_fast && result.is_failure();
            result
        })
        .collect()
}
