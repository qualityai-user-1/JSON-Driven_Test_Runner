"""Console, JSON and HTML reporting."""
import html
import json
from collections import Counter
from pathlib import Path

from .models import Status

ICONS = {
    Status.PASSED: "PASS",
    Status.FAILED: "FAIL",
    Status.ERROR: "ERR ",
    Status.SKIPPED: "SKIP",
}


def summarize(results):
    counts = Counter(r.status for r in results)
    executed = len(results) - counts[Status.SKIPPED]
    rate = counts[Status.PASSED] / executed * 100 if executed else 0.0
    return {
        "total": len(results),
        "passed": counts[Status.PASSED],
        "failed": counts[Status.FAILED],
        "error": counts[Status.ERROR],
        "skipped": counts[Status.SKIPPED],
        "flaky": sum(r.is_flaky for r in results),
        "pass_rate": round(rate, 1),
        "duration_ms": round(sum(r.duration_ms for r in results), 3),
    }


def print_result(result):
    line = f"[{ICONS[result.status]}] {result.case_id}  {result.name}"
    if result.is_flaky:
        line += f"  (flaky, {result.attempts} attempts)"
    print(line)
    if result.message and result.is_failure:
        print(f"       {result.message}")


def print_summary(results):
    summary = summarize(results)
    print("-" * 50)
    for key, value in summary.items():
        print(f"{key.replace('_', ' '):<12} {value}")


def write_json(suite_name, results, path):
    payload = {
        "suite": suite_name,
        "summary": summarize(results),
        "results": [r.to_dict() for r in results],
    }
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, indent=2), encoding="utf-8")


def write_html(suite_name, results, path):
    summary = summarize(results)
    rows = []
    for r in results:
        cells = [r.case_id, r.name, r.status.value,
                 r.attempts, r.duration_ms, r.message]
        tds = "".join(f"<td>{html.escape(str(c))}</td>" for c in cells)
        rows.append(f'<tr class="{r.status.value}">{tds}</tr>')
    cards = " | ".join(f"{k}: {v}" for k, v in summary.items())
    title = html.escape(suite_name)
    page = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>{title} - TestPilot report</title>
<style>
  body {{ font-family: sans-serif; margin: 2rem; }}
  table {{ border-collapse: collapse; width: 100%; }}
  th, td {{ border: 1px solid #ccc; padding: 6px 10px; text-align: left; }}
  .passed {{ background: #e6f6e6; color: #111; }}
  .failed {{ background: #fde8e8; color: #111; }}
  .error {{ background: #fff0d6; color: #111; }}
  .skipped {{ background: #eee; color: #111; }}
</style>
</head>
<body>
<h1>{title}</h1>
<p>{cards}</p>
<table>
<tr><th>ID</th><th>Name</th><th>Status</th><th>Attempts</th>
<th>ms</th><th>Message</th></tr>
{''.join(rows)}
</table>
</body>
</html>
"""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(page, encoding="utf-8")
