//! Console and HTML reporting.
use crate::models::{Status, TestResult};

fn label(status: Status) -> &'static str {
    match status {
        Status::Passed => "PASS",
        Status::Failed => "FAIL",
        Status::Error => "ERR ",
        Status::Skipped => "SKIP",
    }
}

pub fn summary(results: &[TestResult]) -> String {
    let count = |s: Status| results.iter().filter(|r| r.status == s).count();
    let executed = results.len() - count(Status::Skipped);
    let rate = if executed == 0 {
        0.0
    } else {
        count(Status::Passed) as f64 * 100.0 / executed as f64
    };
    let time: f64 = results.iter().map(|r| r.duration_ms).sum();
    format!(
        "total {} | passed {} | failed {} | error {} | skipped {} | pass rate {rate:.1}% | {time:.3} ms",
        results.len(),
        count(Status::Passed),
        count(Status::Failed),
        count(Status::Error),
        count(Status::Skipped),
    )
}

pub fn print(results: &[TestResult]) {
    for r in results {
        let flaky = if r.is_flaky() { "  (flaky)" } else { "" };
        println!("[{}] {}  {}{flaky}", label(r.status), r.case_id, r.name);
        if r.is_failure() {
            println!("       {}", r.message);
        }
    }
    println!("{}\n{}", "-".repeat(50), summary(results));
}

fn escape(text: &str) -> String {
    text.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
}

pub fn html(suite: &str, results: &[TestResult]) -> String {
    let rows: String = results
        .iter()
        .map(|r| {
            format!(
                "<tr><td>{}</td><td>{}</td><td>{}</td><td>{}</td></tr>\n",
                escape(&r.case_id),
                escape(&r.name),
                label(r.status),
                escape(&r.message)
            )
        })
        .collect();
    format!(
        "<!doctype html>\n<meta charset=\"utf-8\">\n<title>{0}</title>\n<h1>{0}</h1>\n\
         <p>{1}</p>\n<table border=\"1\" cellpadding=\"6\">\n\
         <tr><th>ID</th><th>Name</th><th>Status</th><th>Message</th></tr>\n{rows}</table>\n",
        escape(suite),
        summary(results)
    )
}
