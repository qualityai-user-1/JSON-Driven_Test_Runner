# TestPilot (Rust)

A small JSON-driven test runner. Needs a recent stable Rust, no crates.

    cargo test
    cargo run -- sample_suite.json --html report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions to the `match` in `src/actions.rs`.
