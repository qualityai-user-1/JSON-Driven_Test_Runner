package pilot

import (
	"strings"
	"testing"
)

// helper that asserts the supplied function does NOT panic.
func mustNotPanic(t *testing.T, fn func()) {
	t.Helper()
	defer func() {
		if r := recover(); r != nil {
			t.Fatalf("unexpected panic: %v", r)
		}
	}()
	fn()
}

// helper that asserts the supplied function panics with a message containing substr.
func mustPanicWith(t *testing.T, fn func(), substr string) {
	t.Helper()
	defer func() {
		if r := recover(); r == nil {
			t.Fatalf("expected panic but function returned normally")
		} else {
			msg, ok := r.(string)
			if !ok {
				t.Fatalf("panic value is not a string: %v", r)
			}
			if !strings.Contains(msg, substr) {
				t.Fatalf("panic message %q does not contain expected substring %q", msg, substr)
			}
		}
	}()
	fn()
}

// TestRegisterDuplicatePanics verifies that registering the same action name twice
// triggers a panic with the expected message.
func TestRegisterDuplicatePanics(t *testing.T) {
	// Ensure a clean state for the test name.
	const name = "dup_action"
	delete(actions, name)

	dummy := func(_ []any) (any, error) { return nil, nil }

	// First registration must succeed without panic.
	mustNotPanic(t, func() { Register(name, dummy) })

	// Second registration must panic with the appropriate message.
	mustPanicWith(t, func() { Register(name, dummy) }, "action already registered")
}
