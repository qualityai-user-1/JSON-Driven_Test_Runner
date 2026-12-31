package pilot

import (
	"reflect"
	"testing"
)

// TestRegisterNewAction verifies that Register adds a new action without panicking
// and that the action is stored correctly in the internal actions map.
func TestRegisterNewAction(t *testing.T) {
	const name = "test_action"

	// Ensure the test name is not already registered (should be true in a clean run).
	if _, exists := actions[name]; exists {
		t.Fatalf("action %q already exists before test execution", name)
	}

	// Define the action to register.
	fn := func(args []any) (any, error) { return nil, nil }

	// Recover from any panic to fail the test if Register panics.
	defer func() {
		if r := recover(); r != nil {
			t.Fatalf("unexpected panic during Register: %v", r)
		}

		// After Register returns, verify the action is stored.
		stored, ok := actions[name]
		if !ok {
			t.Fatalf("action %q was not stored in the actions map", name)
		}
		// Compare the function pointers to ensure the exact function was stored.
		if reflect.ValueOf(stored).Pointer() != reflect.ValueOf(fn).Pointer() {
			t.Fatalf("stored function does not match the registered function")
		}

		// Clean up for other tests.
		delete(actions, name)
	}()

	// Execute the function under test.
	Register(name, fn)
}
