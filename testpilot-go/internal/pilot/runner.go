package pilot

import (
	"errors"
	"fmt"
	"slices"
	"sort"
	"strings"
	"sync"
	"time"
)

type Options struct {
	Workers  int
	FailFast bool
}

// Select filters cases by tag and priority, highest priority first.
func Select(suite Suite, tag, maxPriority string) []TestCase {
	limit, ok := priorities[maxPriority]
	if !ok {
		limit = 2
	}
	var out []TestCase
	for _, c := range suite.Cases {
		if (tag == "" || slices.Contains(c.Tags, tag)) && priorities[c.Priority] <= limit {
			out = append(out, c)
		}
	}
	sort.Slice(out, func(i, j int) bool {
		a, b := priorities[out[i].Priority], priorities[out[j].Priority]
		if a != b {
			return a < b
		}
		return out[i].ID < out[j].ID
	})
	return out
}

// Run executes cases and returns results in the same order.
func Run(cases []TestCase, opts Options) []Result {
	workers := max(opts.Workers, 1)
	if opts.FailFast {
		workers = 1
	}
	results := make([]Result, len(cases))
	jobs := make(chan int)
	var wg sync.WaitGroup
	for range workers {
		wg.Add(1)
		go func() {
			defer wg.Done()
			stopped := false // only matters with a single worker
			for i := range jobs {
				if stopped {
					results[i] = skipped(cases[i], "fail-fast")
					continue
				}
				results[i] = RunCase(cases[i])
				stopped = opts.FailFast && results[i].IsFailure()
			}
		}()
	}
	for i := range cases {
		jobs <- i
	}
	close(jobs)
	wg.Wait()
	return results
}

func skipped(c TestCase, why string) Result {
	return Result{CaseID: c.ID, Name: c.Name, Status: Skipped, Message: why}
}

// RunCase executes one case, retrying if allowed.
func RunCase(c TestCase) Result {
	if c.Skip {
		return skipped(c, "marked skip")
	}
	start := time.Now()
	result := Result{CaseID: c.ID, Name: c.Name}
	for {
		result.Attempts++
		result.Status, result.Message = attempt(c)
		if result.Status == Passed || result.Attempts > c.Retries {
			break
		}
	}
	result.DurationMs = float64(time.Since(start).Microseconds()) / 1000
	return result
}

func attempt(c TestCase) (Status, string) {
	vars := map[string]any{}
	for i, step := range c.Steps {
		if err := runStep(step, vars); err != nil {
			message := fmt.Sprintf("step %d (%s): %v", i+1, step.Action, err)
			var assertion AssertionError
			if errors.As(err, &assertion) {
				return Failed, message
			}
			return Errored, message
		}
	}
	return Passed, ""
}

func runStep(step Step, vars map[string]any) (err error) {
	defer func() {
		if r := recover(); r != nil {
			err = fmt.Errorf("panic: %v", r)
		}
	}()
	action, ok := actions[step.Action]
	if !ok {
		return errors.New("unknown action")
	}
	args := make([]any, len(step.Args))
	for i, a := range step.Args {
		if args[i], err = resolve(a, vars); err != nil {
			return err
		}
	}
	value, err := action(args)
	if err == nil && step.SaveAs != "" {
		vars[step.SaveAs] = value
	}
	return err
}

// resolve replaces "$name" strings with saved values, including nested ones.
func resolve(value any, vars map[string]any) (any, error) {
	var err error
	switch v := value.(type) {
	case string:
		if name, found := strings.CutPrefix(v, "$"); found {
			saved, ok := vars[name]
			if !ok {
				return nil, fmt.Errorf("undefined variable %s", v)
			}
			return saved, nil
		}
	case []any:
		out := make([]any, len(v))
		for i := range v {
			if out[i], err = resolve(v[i], vars); err != nil {
				return nil, err
			}
		}
		return out, nil
	case map[string]any:
		out := map[string]any{}
		for k := range v {
			if out[k], err = resolve(v[k], vars); err != nil {
				return nil, err
			}
		}
		return out, nil
	}
	return value, nil
}
