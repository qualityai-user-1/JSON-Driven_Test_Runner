// Package pilot runs JSON-defined test suites.
package pilot

import (
	"encoding/json"
	"errors"
	"fmt"
	"os"
)

type Status string

const (
	Passed  Status = "passed"
	Failed  Status = "failed"
	Errored Status = "error"
	Skipped Status = "skipped"
)

var priorities = map[string]int{"P0": 0, "P1": 1, "P2": 2}

type Step struct {
	Action string `json:"action"`
	Args   []any  `json:"args"`
	SaveAs string `json:"save_as"`
}

type TestCase struct {
	ID       string   `json:"id"`
	Name     string   `json:"name"`
	Steps    []Step   `json:"steps"`
	Priority string   `json:"priority"`
	Tags     []string `json:"tags"`
	Retries  int      `json:"retries"`
	Skip     bool     `json:"skip"`
}

type Suite struct {
	Name  string     `json:"name"`
	Cases []TestCase `json:"cases"`
}

type Result struct {
	CaseID     string  `json:"caseId"`
	Name       string  `json:"name"`
	Status     Status  `json:"status"`
	DurationMs float64 `json:"durationMs"`
	Attempts   int     `json:"attempts"`
	Message    string  `json:"message"`
}

func (r Result) IsFailure() bool { return r.Status == Failed || r.Status == Errored }

func (r Result) IsFlaky() bool { return r.Status == Passed && r.Attempts > 1 }

// Parse decodes and validates a suite.
func Parse(data []byte) (Suite, error) {
	var suite Suite
	if err := json.Unmarshal(data, &suite); err != nil {
		return suite, fmt.Errorf("invalid JSON: %w", err)
	}
	if len(suite.Cases) == 0 {
		return suite, errors.New("suite has no test cases")
	}
	if suite.Name == "" {
		suite.Name = "Unnamed suite"
	}
	seen := map[string]bool{}
	for i := range suite.Cases {
		c := &suite.Cases[i]
		if c.Priority == "" {
			c.Priority = "P1"
		}
		if err := validate(*c); err != nil {
			return suite, err
		}
		if seen[c.ID] {
			return suite, fmt.Errorf("duplicate case id: %s", c.ID)
		}
		seen[c.ID] = true
	}
	return suite, nil
}

func validate(c TestCase) error {
	if c.ID == "" || c.Name == "" {
		return errors.New("each case needs an id and name")
	}
	if len(c.Steps) == 0 {
		return fmt.Errorf("%s: has no steps", c.ID)
	}
	if _, ok := priorities[c.Priority]; !ok {
		return fmt.Errorf("%s: unknown priority", c.ID)
	}
	if c.Retries < 0 {
		return fmt.Errorf("%s: retries must be >= 0", c.ID)
	}
	for _, s := range c.Steps {
		if s.Action == "" {
			return fmt.Errorf("%s: a step has no action", c.ID)
		}
	}
	return nil
}

// Load reads a suite from a file.
func Load(path string) (Suite, error) {
	data, err := os.ReadFile(path)
	if err != nil {
		return Suite{}, err
	}
	return Parse(data)
}
