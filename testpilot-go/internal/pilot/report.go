package pilot

import (
	"encoding/json"
	"fmt"
	"html/template"
	"io"
	"math"
	"strings"
)

type Summary struct {
	Total    int     `json:"total"`
	Passed   int     `json:"passed"`
	Failed   int     `json:"failed"`
	Error    int     `json:"error"`
	Skipped  int     `json:"skipped"`
	Flaky    int     `json:"flaky"`
	PassRate float64 `json:"passRate"`
}

// Summarize counts results by status.
func Summarize(results []Result) Summary {
	counts := map[Status]int{}
	s := Summary{Total: len(results)}
	for _, r := range results {
		counts[r.Status]++
		if r.IsFlaky() {
			s.Flaky++
		}
	}
	s.Passed, s.Failed = counts[Passed], counts[Failed]
	s.Error, s.Skipped = counts[Errored], counts[Skipped]
	if executed := s.Total - s.Skipped; executed > 0 {
		s.PassRate = math.Round(float64(s.Passed)/float64(executed)*1000) / 10
	}
	return s
}

// Print writes a console report.
func Print(w io.Writer, results []Result) {
	for _, r := range results {
		fmt.Fprintf(w, "[%s] %s  %s", r.Status, r.CaseID, r.Name)
		if r.IsFlaky() {
			fmt.Fprintf(w, "  (flaky, %d attempts)", r.Attempts)
		}
		fmt.Fprintln(w)
		if r.IsFailure() {
			fmt.Fprintf(w, "       %s\n", r.Message)
		}
	}
	fmt.Fprintln(w, strings.Repeat("-", 50))
	fmt.Fprintf(w, "%+v\n", Summarize(results))
}

// WriteJSON writes a machine-readable report.
func WriteJSON(w io.Writer, suite string, results []Result) error {
	encoder := json.NewEncoder(w)
	encoder.SetIndent("", "  ")
	return encoder.Encode(map[string]any{
		"suite": suite, "summary": Summarize(results), "results": results,
	})
}

var page = template.Must(template.New("report").Parse(`<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>{{.Suite}} - TestPilot report</title>
<style>
  body { font-family: sans-serif; margin: 2rem; }
  table { border-collapse: collapse; width: 100%; }
  th, td { border: 1px solid #ccc; padding: 6px 10px; }
</style>
</head>
<body>
<h1>{{.Suite}}</h1>
<p>{{printf "%+v" .Summary}}</p>
<table>
<tr><th>ID</th><th>Name</th><th>Status</th><th>Attempts</th><th>Message</th></tr>
{{range .Results}}<tr><td>{{.CaseID}}</td><td>{{.Name}}</td><td>{{.Status}}</td><td>{{.Attempts}}</td><td>{{.Message}}</td></tr>
{{end}}</table>
</body>
</html>
`))

// WriteHTML writes an HTML report; values are escaped by the template.
func WriteHTML(w io.Writer, suite string, results []Result) error {
	return page.Execute(w, map[string]any{
		"Suite": suite, "Summary": Summarize(results), "Results": results,
	})
}
