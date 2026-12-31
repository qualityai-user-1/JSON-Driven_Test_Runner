package pilot

import (
	"errors"
	"strings"
	"testing"
)

func step(action string, args ...any) Step { return Step{Action: action, Args: args} }

func testCase(id string, steps ...Step) TestCase {
	return TestCase{ID: id, Name: id, Priority: "P1", Steps: steps}
}

func TestStatuses(t *testing.T) {
	tests := []struct {
		name string
		step Step
		want Status
	}{
		{"pass", step("set", 1.0), Passed},
		{"fail", step("assert_equal", 1.0, 2.0), Failed},
		{"unknown", step("nope"), Errored},
		{"undefined", step("set", "$x"), Errored},
		{"divide by zero", step("divide", 1.0, 0.0), Errored},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := RunCase(testCase("T", tt.step)); got.Status != tt.want {
				t.Errorf("got %s, want %s", got.Status, tt.want)
			}
		})
	}
}

func TestRetryMarksFlaky(t *testing.T) {
	calls := 0
	Register("flaky", func([]any) (any, error) {
		calls++
		if calls == 1 {
			return nil, errors.New("first call fails")
		}
		return true, nil
	})
	c := testCase("F", step("flaky"))
	c.Retries = 2
	if r := RunCase(c); !r.IsFlaky() || r.Attempts != 2 {
		t.Errorf("unexpected result %+v", r)
	}
}

func TestFailFast(t *testing.T) {
	cases := []TestCase{testCase("A", step("nope")), testCase("B", step("set", 1.0))}
	results := Run(cases, Options{Workers: 4, FailFast: true})
	if results[1].Status != Skipped {
		t.Errorf("got %s, want skipped", results[1].Status)
	}
}

func TestDuplicateIDs(t *testing.T) {
	one := `{"id":"A","name":"a","steps":[{"action":"set"}]}`
	if _, err := Parse([]byte(`{"cases":[` + one + "," + one + "]}")); err == nil {
		t.Error("expected an error")
	}
}

func TestHTMLEscaping(t *testing.T) {
	var out strings.Builder
	if err := WriteHTML(&out, "<x>", nil); err != nil {
		t.Fatal(err)
	}
	if !strings.Contains(out.String(), "&lt;x&gt;") {
		t.Error("suite name was not escaped")
	}
}
