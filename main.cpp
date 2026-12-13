#include <iostream>
#include "CliParser.hpp"
#include "Report.hpp"
#include "ThreadPool.hpp"
using namespace std;

const char* usage =
    "Usage: log_analyzer --input FILE [--level LEVEL] [--from TIME] [--to TIME]\n"
    "                    [--contains TEXT] [--pattern REGEX] [--threads N]\n"
    "                    [--out report.json|report.csv]\n";

bool endsWith(const string& text, const string& end) {
    return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
}

int main(int argc, char** argv) {
    Options options;
    string error;
    if (!parseArgs(argc, argv, options, error)) {
        cerr << error << "\n\n" << usage;
        return 1;
    }
    if (options.help) {
        cout << usage;
        return 0;
    }

    bool csv = endsWith(options.out, ".csv");
    if (!options.out.empty() && !csv && !endsWith(options.out, ".json")) {
        cerr << "Report file must end with .json or .csv\n";
        return 1;
    }

    try {
        if (!options.pattern.empty()) {
            options.filter.pattern = regex(options.pattern, regex::optimize);
            options.filter.hasPattern = true;
        }
    } catch (const regex_error&) {
        cerr << "Invalid regular expression: " << options.pattern << "\n";
        return 1;
    }

    try {
        ChunkReader reader(options.input);
        if (!reader.isOpen()) {
            cerr << "Cannot open " << options.input << "\n";
            return 1;
        }

        Stats stats = analyze(reader, options.filter, options.threads);
        printReport(stats);

        if (csv) saveCsv(stats, options.out);
        else if (!options.out.empty()) saveJson(stats, options.out);
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
