//! Data models and suite validation.
use crate::json::{self, Json};
use std::collections::HashSet;

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Status {
    Passed,
    Failed,
    Error,
    Skipped,
}

pub struct Step {
    pub action: String,
    pub args: Vec<Json>,
    pub save_as: Option<String>,
}

pub struct TestCase {
    pub id: String,
    pub name: String,
    pub steps: Vec<Step>,
    pub priority: u8,
    pub tags: Vec<String>,
    pub retries: u32,
    pub skip: bool,
}

pub struct TestResult {
    pub case_id: String,
    pub name: String,
    pub status: Status,
    pub attempts: u32,
    pub duration_ms: f64,
    pub message: String,
}

impl TestResult {
    pub fn is_failure(&self) -> bool {
        matches!(self.status, Status::Failed | Status::Error)
    }

    pub fn is_flaky(&self) -> bool {
        self.status == Status::Passed && self.attempts > 1
    }
}

pub struct Suite {
    pub name: String,
    pub cases: Vec<TestCase>,
}

pub fn parse_priority(text: &str) -> Result<u8, String> {
    match text {
        "P0" => Ok(0),
        "P1" => Ok(1),
        "P2" => Ok(2),
        _ => Err(format!("unknown priority: {text}")),
    }
}

fn text(data: &Json, key: &str) -> Result<String, String> {
    data.get(key)
        .and_then(Json::as_str)
        .map(String::from)
        .ok_or_else(|| format!("missing string field '{key}'"))
}

fn list<'a>(data: &'a Json, key: &str) -> Result<&'a [Json], String> {
    match data.get(key) {
        None => Ok(&[]),
        Some(Json::Arr(items)) => Ok(items),
        Some(_) => Err(format!("'{key}' must be a list")),
    }
}

fn parse_step(data: &Json) -> Result<Step, String> {
    Ok(Step {
        action: text(data, "action")?,
        args: list(data, "args")?.to_vec(),
        save_as: data.get("save_as").and_then(Json::as_str).map(String::from),
    })
}

fn parse_case(data: &Json) -> Result<TestCase, String> {
    let id = text(data, "id")?;
    let steps = list(data, "steps")?
        .iter()
        .map(parse_step)
        .collect::<Result<Vec<_>, _>>()?;
    if steps.is_empty() {
        return Err(format!("{id}: has no steps"));
    }
    let priority = match data.get("priority") {
        None => 1,
        Some(_) => parse_priority(&text(data, "priority")?)?,
    };
    let retries = match data.get("retries") {
        None => 0,
        Some(Json::Num(n)) if (0.0..=100.0).contains(n) && n.fract() == 0.0 => {
            *n as u32
        }
        Some(_) => return Err(format!("{id}: retries must be 0 to 100")),
    };
    let tags = list(data, "tags")?
        .iter()
        .filter_map(Json::as_str)
        .map(String::from)
        .collect();
    let name = text(data, "name")?;
    let skip = data.get("skip") == Some(&Json::Bool(true));
    Ok(TestCase { id, name, steps, priority, tags, retries, skip })
}

pub fn parse_suite(source: &str) -> Result<Suite, String> {
    let data = json::parse(source)?;
    let cases = list(&data, "cases")?
        .iter()
        .map(parse_case)
        .collect::<Result<Vec<_>, _>>()?;
    if cases.is_empty() {
        return Err("suite has no test cases".into());
    }
    let mut seen = HashSet::new();
    for case in &cases {
        if !seen.insert(case.id.as_str()) {
            return Err(format!("duplicate case id: {}", case.id));
        }
    }
    let name = text(&data, "name").unwrap_or_else(|_| "Unnamed suite".into());
    Ok(Suite { name, cases })
}
