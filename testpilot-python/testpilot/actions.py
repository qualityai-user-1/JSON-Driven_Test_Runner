"""Registry of actions that test steps can call."""

ACTIONS = {}


def action(name):
    """Decorator that registers a function as a step action."""
    def register(func):
        if name in ACTIONS:
            raise KeyError(f"Action already registered: {name}")
        ACTIONS[name] = func
        return func
    return register


@action("set")
def set_value(value):
    return value


@action("add")
def add(*numbers):
    return sum(numbers)


@action("multiply")
def multiply(*numbers):
    result = 1
    for number in numbers:
        result *= number
    return result


@action("divide")
def divide(a, b):
    return a / b


@action("concat")
def concat(*parts):
    return "".join(str(p) for p in parts)


@action("upper")
def upper(text):
    return text.upper()


@action("length")
def length(value):
    return len(value)


@action("get")
def get_key(mapping, key):
    return mapping[key]


@action("assert_equal")
def assert_equal(actual, expected):
    assert actual == expected, f"expected {expected!r}, got {actual!r}"
    return True


@action("assert_contains")
def assert_contains(container, item):
    assert item in container, f"{item!r} not found in {container!r}"
    return True


@action("assert_less")
def assert_less(actual, limit):
    assert actual < limit, f"{actual!r} is not less than {limit!r}"
    return True


@action("assert_type")
def assert_type(value, type_name):
    actual = type(value).__name__
    assert actual == type_name, f"expected {type_name}, got {actual}"
    return True
