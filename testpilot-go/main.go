// Command testpilot runs JSON-defined test suites.
package main

import (
	"flag"
	"fmt"
	"io"
	"os"

	"testpilot/internal/pilot"
)

func save(path string, write func(io.Writer) error) error {
	file, err := os.Create(path)
	if err != nil {
		return err
	}
	if err := write(file); err != nil {
		file.Close()
		return err
	}
	return file.Close()
}

func run(args []string) (int, error) {
	flags := flag.NewFlagSet("testpilot", flag.ContinueOnError)
	suitePath := flags.String("suite", "sample_suite.json", "suite file")
	tag := flags.String("tag", "", "only run cases with this tag")
	priority := flags.String("priority", "P2", "run this priority and higher")
	workers := flags.Int("workers", 1, "parallel workers")
	failFast := flags.Bool("fail-fast", false, "stop after the first failure")
	jsonPath := flags.String("json", "", "write a JSON report")
	htmlPath := flags.String("html", "", "write an HTML report")
	if err := flags.Parse(args); err != nil {
		return 2, err
	}
	if *priority != "P0" && *priority != "P1" && *priority != "P2" {
		return 2, fmt.Errorf("unknown priority %q", *priority)
	}

	suite, err := pilot.Load(*suitePath)
	if err != nil {
		return 2, err
	}
	cases := pilot.Select(suite, *tag, *priority)
	if len(cases) == 0 {
		return 2, fmt.Errorf("no test cases match the filters")
	}
	results := pilot.Run(cases, pilot.Options{Workers: *workers, FailFast: *failFast})
	pilot.Print(os.Stdout, results)

	if *jsonPath != "" {
		err = save(*jsonPath, func(w io.Writer) error {
			return pilot.WriteJSON(w, suite.Name, results)
		})
		if err != nil {
			return 2, err
		}
	}
	if *htmlPath != "" {
		err = save(*htmlPath, func(w io.Writer) error {
			return pilot.WriteHTML(w, suite.Name, results)
		})
		if err != nil {
			return 2, err
		}
	}
	for _, r := range results {
		if r.IsFailure() {
			return 1, nil
		}
	}
	return 0, nil
}

func main() {
	code, err := run(os.Args[1:])
	if err != nil {
		fmt.Fprintln(os.Stderr, "Error:", err)
	}
	os.Exit(code)
}
