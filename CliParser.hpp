#pragma once
#include <algorithm>
#include <cctype>
#include <charconv>
#include <string>
#include <thread>
#include "LogParser.hpp"
using namespace std;

struct Options {
    string input, out, pattern;
    Filter filter;
    int threads = max(1u, thread::hardware_concurrency());
    bool help = false;
};

inline bool validTime(const string& text) {
    if (text.size() < 10 || text.size() > 19) return false;
    for (char c : text) {
        if (!isdigit((unsigned char)c) && c != '-' && c != ':' && c != ' ') return false;
    }
    return true;
}

inline bool parseThreads(const string& text, int& threads) {
    int value = 0;
    const char* end = text.data() + text.size();
    auto [stop, error] = from_chars(text.data(), end, value);
    if (error != errc() || stop != end || value < 1) return false;
    threads = value;
    return true;
}

inline bool parseArgs(int argc, char** argv, Options& options, string& error) {
    for (int i = 1; i < argc; i++) {
        string key = argv[i];
        if (key == "--help") {
            options.help = true;
            return true;
        }
        if (i + 1 >= argc) {
            error = "Missing value for " + key;
            return false;
        }
        string value = argv[++i];

        if (key == "--input") options.input = value;
        else if (key == "--out") options.out = value;
        else if (key == "--level") options.filter.level = value;
        else if (key == "--contains") options.filter.contains = value;
        else if (key == "--pattern") options.pattern = value;
        else if (key == "--from" || key == "--to") {
            if (!validTime(value)) {
                error = "Invalid time for " + key + ": " + value;
                return false;
            }
            (key == "--from" ? options.filter.from : options.filter.to) = value;
        } else if (key == "--threads") {
            if (!parseThreads(value, options.threads)) {
                error = "Invalid value for --threads: " + value;
                return false;
            }
        } else {
            error = "Unknown argument: " + key;
            return false;
        }
    }

    if (options.input.empty()) {
        error = "Missing --input";
        return false;
    }
    return true;
}
