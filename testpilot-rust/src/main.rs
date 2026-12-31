use std::process::ExitCode;
use std::{env, fs};
use testpilot::{models, report, runner};

const USAGE: &str =
    "usage: testpilot <suite.json> [--tag t] [--priority P0|P1|P2] [--fail-fast] [--html file]";

fn run(args: &[String]) -> Result<bool, String> {
    let path = args.first().ok_or(USAGE)?;
    let mut tags = Vec::new();
    let mut priority = 2;
    let mut fail_fast = false;
    let mut html = None;

    let mut rest = args[1..].iter();
    while let Some(flag) = rest.next() {
        let mut value = || rest.next().ok_or(format!("missing value for {flag}"));
        match flag.as_str() {
            "--tag" => tags.push(value()?.clone()),
            "--priority" => priority = models::parse_priority(value()?)?,
            "--html" => html = Some(value()?.clone()),
            "--fail-fast" => fail_fast = true,
            _ => return Err(format!("unknown option {flag}")),
        }
    }

    let source = fs::read_to_string(path).map_err(|e| format!("{path}: {e}"))?;
    let suite = models::parse_suite(&source)?;
    let cases = runner::select(&suite, &tags, priority);
    if cases.is_empty() {
        return Err("no test cases match the filters".into());
    }
    let results = runner::run_cases(&cases, fail_fast);
    report::print(&results);
    if let Some(file) = html {
        fs::write(&file, report::html(&suite.name, &results))
            .map_err(|e| format!("{file}: {e}"))?;
    }
    Ok(results.iter().any(|r| r.is_failure()))
}

fn main() -> ExitCode {
    let args: Vec<String> = env::args().skip(1).collect();
    match run(&args) {
        Ok(false) => ExitCode::SUCCESS,
        Ok(true) => ExitCode::from(1),
        Err(message) => {
            eprintln!("Error: {message}");
            ExitCode::from(2)
        }
    }
}
