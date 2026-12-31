"""Core data models for TestPilot."""
from dataclasses import dataclass, field, asdict
from enum import Enum


class Status(str, Enum):
    PASSED = "passed"
    FAILED = "failed"
    ERROR = "error"
    SKIPPED = "skipped"


class Priority(int, Enum):
    P0 = 0
    P1 = 1
    P2 = 2


class ValidationError(ValueError):
    """Raised when a suite definition is invalid."""


@dataclass
class Step:
    action: str
    args: list = field(default_factory=list)
    save_as: str = ""

    @classmethod
    def from_dict(cls, data):
        if not isinstance(data, dict) or "action" not in data:
            raise ValidationError(f"Step needs an 'action': {data!r}")
        args = data.get("args", [])
        if not isinstance(args, list):
            raise ValidationError(f"'args' must be a list: {data!r}")
        return cls(data["action"], args, data.get("save_as", ""))


@dataclass
class TestCase:
    id: str
    name: str
    steps: list
    priority: Priority = Priority.P1
    tags: list = field(default_factory=list)
    retries: int = 0
    skip: bool = False

    @classmethod
    def from_dict(cls, data):
        for key in ("id", "name", "steps"):
            if key not in data:
                raise ValidationError(f"Test case is missing '{key}'")
        if not data["steps"]:
            raise ValidationError(f"{data['id']}: has no steps")
        try:
            priority = Priority[data.get("priority", "P1")]
        except KeyError:
            raise ValidationError(f"{data['id']}: unknown priority")
        retries = data.get("retries", 0)
        if not isinstance(retries, int) or retries < 0:
            raise ValidationError(f"{data['id']}: retries must be >= 0")
        return cls(
            id=data["id"],
            name=data["name"],
            steps=[Step.from_dict(s) for s in data["steps"]],
            priority=priority,
            tags=list(data.get("tags", [])),
            retries=retries,
            skip=bool(data.get("skip", False)),
        )


@dataclass
class Result:
    case_id: str
    name: str
    status: Status
    duration_ms: float = 0.0
    attempts: int = 1
    message: str = ""

    @property
    def is_failure(self):
        return self.status in (Status.FAILED, Status.ERROR)

    @property
    def is_flaky(self):
        return self.status == Status.PASSED and self.attempts > 1

    def to_dict(self):
        data = asdict(self)
        data["status"] = self.status.value
        return data


@dataclass
class Suite:
    name: str
    cases: list

    @classmethod
    def from_dict(cls, data):
        cases = [TestCase.from_dict(c) for c in data.get("cases", [])]
        if not cases:
            raise ValidationError("Suite has no test cases")
        ids = [c.id for c in cases]
        duplicates = sorted({i for i in ids if ids.count(i) > 1})
        if duplicates:
            raise ValidationError(f"Duplicate case ids: {duplicates}")
        return cls(data.get("name", "Unnamed suite"), cases)
