use testpilot::models::{parse_suite, Status};
use testpilot::{report, runner};

fn case(id: &str, steps: &str) -> String {
    format!(r#"{{"id":"{id}","name":"<{id}>","steps":{steps}}}"#)
}

fn status(steps: &str) -> Status {
    let source = format!(r#"{{"cases":[{}]}}"#, case("T", steps));
    runner::run_case(&parse_suite(&source).unwrap().cases[0]).status
}

#[test]
fn statuses() {
    assert_eq!(status(r#"[{"action":"set","args":[1]}]"#), Status::Passed);
    assert_eq!(status(r#"[{"action":"assert_equal","args":[1,2]}]"#), Status::Failed);
    assert_eq!(status(r#"[{"action":"nope"}]"#), Status::Error);
    assert_eq!(status(r#"[{"action":"set","args":["$x"]}]"#), Status::Error);
}

#[test]
fn fail_fast_and_html_escaping() {
    let crash = r#"[{"action":"divide","args":[1,0]}]"#;
    let source = format!(r#"{{"cases":[{},{}]}}"#, case("A", crash), case("B", crash));
    let suite = parse_suite(&source).unwrap();
    let results = runner::run_cases(&runner::select(&suite, &[], 2), true);
    assert_eq!(results[1].status, Status::Skipped);
    assert!(report::html("s", &results).contains("&lt;A&gt;"));
}

#[test]
fn invalid_suites_are_rejected() {
    let one = case("A", r#"[{"action":"set"}]"#);
    assert!(parse_suite(&format!(r#"{{"cases":[{one},{one}]}}"#)).is_err());
    assert!(parse_suite("{").is_err());
}
