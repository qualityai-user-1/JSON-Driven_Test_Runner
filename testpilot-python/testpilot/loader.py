"""Loading suites from JSON files."""
import json
from pathlib import Path

from .models import Suite, ValidationError


def load_suite(path):
    path = Path(path)
    if not path.is_file():
        raise ValidationError(f"Suite file not found: {path}")
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        raise ValidationError(f"Invalid JSON at line {exc.lineno}: {exc.msg}")
    if not isinstance(data, dict):
        raise ValidationError("Top level of a suite must be an object")
    return Suite.from_dict(data)
