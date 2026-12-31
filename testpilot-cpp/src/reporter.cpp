#include "reporter.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>

namespace tp {
namespace {

std::string escape(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}

long count(const std::vector<Result>& results, Status status) {
    return std::count_if(results.begin(), results.end(),
        [status](const Result& r) { return r.status == status; });
}

std::string summary(const std::vector<Result>& results) {
    std::ostringstream out;
    out << "total " << results.size()
        << " | passed " << count(results, Status::Passed)
        << " | failed " << count(results, Status::Failed)
        << " | error " << count(results, Status::Error)
        << " | skipped " << count(results, Status::Skipped);
    return out.str();
}

}  // namespace

void printReport(const std::vector<Result>& results) {
    for (const auto& r : results) {
        std::cout << '[' << statusName(r.status) << "] " << r.caseId
                  << "  " << r.name;
        if (r.isFlaky()) std::cout << "  (flaky)";
        std::cout << '\n';
        if (r.isFailure()) std::cout << "       " << r.message << '\n';
    }
    std::cout << std::string(50, '-') << '\n' << summary(results) << '\n';
}

std::string htmlReport(const std::string& suite,
                       const std::vector<Result>& results) {
    std::ostringstream out;
    out << "<!doctype html>\n<meta charset=\"utf-8\">\n<title>"
        << escape(suite) << "</title>\n<h1>" << escape(suite) << "</h1>\n<p>"
        << summary(results) << "</p>\n<table border=\"1\" cellpadding=\"6\">\n"
        << "<tr><th>ID</th><th>Name</th><th>Status</th><th>Message</th></tr>\n";
    for (const auto& r : results) {
        out << "<tr><td>" << escape(r.caseId) << "</td><td>"
            << escape(r.name) << "</td><td>" << statusName(r.status)
            << "</td><td>" << escape(r.message) << "</td></tr>\n";
    }
    out << "</table>\n";
    return out.str();
}

}  // namespace tp
