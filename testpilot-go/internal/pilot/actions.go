package pilot

import (
	"errors"
	"fmt"
	"reflect"
	"strings"
)

// Action is a function a test step can call.
type Action func(args []any) (any, error)

// AssertionError marks a failed check, as opposed to a broken test.
type AssertionError struct{ Message string }

func (e AssertionError) Error() string { return e.Message }

var actions = map[string]Action{}

// Register adds a new action.
func Register(name string, fn Action) {
	if _, exists := actions[name]; exists {
		panic("action already registered: " + name)
	}
	actions[name] = fn
}

func numbers(args []any) ([]float64, error) {
	out := make([]float64, len(args))
	for i, a := range args {
		n, ok := a.(float64)
		if !ok {
			return nil, fmt.Errorf("expected a number, got %v", a)
		}
		out[i] = n
	}
	return out, nil
}

func arity(n int, fn Action) Action {
	return func(args []any) (any, error) {
		if len(args) != n {
			return nil, fmt.Errorf("expected %d arguments, got %d", n, len(args))
		}
		return fn(args)
	}
}

func check(ok bool, format string, values ...any) (any, error) {
	if !ok {
		return nil, AssertionError{fmt.Sprintf(format, values...)}
	}
	return true, nil
}

func fold(start float64, op func(a, b float64) float64) Action {
	return func(args []any) (any, error) {
		values, err := numbers(args)
		if err != nil {
			return nil, err
		}
		total := start
		for _, v := range values {
			total = op(total, v)
		}
		return total, nil
	}
}

func init() {
	Register("set", arity(1, func(a []any) (any, error) { return a[0], nil }))
	Register("add", fold(0, func(a, b float64) float64 { return a + b }))
	Register("multiply", fold(1, func(a, b float64) float64 { return a * b }))
	Register("divide", arity(2, func(a []any) (any, error) {
		n, err := numbers(a)
		if err != nil {
			return nil, err
		}
		if n[1] == 0 {
			return nil, errors.New("division by zero")
		}
		return n[0] / n[1], nil
	}))
	Register("concat", func(a []any) (any, error) {
		var b strings.Builder
		for _, v := range a {
			fmt.Fprint(&b, v)
		}
		return b.String(), nil
	})
	Register("get", arity(2, func(a []any) (any, error) {
		object, ok1 := a[0].(map[string]any)
		key, ok2 := a[1].(string)
		if !ok1 || !ok2 {
			return nil, errors.New("get needs an object and a key")
		}
		value, found := object[key]
		if !found {
			return nil, fmt.Errorf("missing key %s", key)
		}
		return value, nil
	}))
	Register("assert_equal", arity(2, func(a []any) (any, error) {
		return check(reflect.DeepEqual(a[0], a[1]), "expected %v, got %v", a[1], a[0])
	}))
	Register("assert_contains", arity(2, func(a []any) (any, error) {
		text, ok1 := a[0].(string)
		part, ok2 := a[1].(string)
		if !ok1 || !ok2 {
			return nil, errors.New("assert_contains needs strings")
		}
		return check(strings.Contains(text, part), "%q not found in %q", part, text)
	}))
	Register("assert_less", arity(2, func(a []any) (any, error) {
		n, err := numbers(a)
		if err != nil {
			return nil, err
		}
		return check(n[0] < n[1], "%v is not less than %v", n[0], n[1])
	}))
}
