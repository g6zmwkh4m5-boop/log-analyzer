#pragma once
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "LogParser.hpp"
using namespace std;

using Counts = vector<pair<string, long long>>;

inline Counts top(const unordered_map<string, long long>& counts, size_t n) {
    Counts result(counts.begin(), counts.end());
    sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
    });
    if (result.size() > n) result.resize(n);
    return result;
}

inline string escapeJson(const string& text) {
    string result;
    for (char c : text) {
        if (c == '"' || c == '\\') result += '\\';
        if ((unsigned char)c < 32) result += ' ';
        else result += c;
    }
    return result;
}

inline string escapeCsv(const string& text) {
    string result = "\"";
    for (char c : text) {
        if (c == '"') result += '"';
        result += c;
    }
    return result + "\"";
}

inline void checkWritten(ofstream& file, const string& path) {
    file.flush();
    if (!file) throw runtime_error("Cannot write to " + path);
}

inline void printReport(const Stats& stats) {
    cout << "Lines:   " << stats.lines << "\n";
    cout << "Matched: " << stats.matched << "\n\n";

    cout << left << setw(10) << "Level" << "Count\n";
    for (auto& [level, count] : top(stats.levels, 10)) {
        cout << setw(10) << level << count << "\n";
    }

    cout << "\nTop causes:\n";
    for (auto& [cause, count] : top(stats.causes, 5)) {
        cout << setw(10) << count << cause << "\n";
    }

    Counts peak = top(stats.minutes, 1);
    if (!peak.empty()) {
        cout << "\nPeak minute: " << peak[0].first << " (" << peak[0].second << " errors)\n";
    }
}

inline void saveJson(const Stats& stats, const string& path) {
    ofstream file(path);
    checkWritten(file, path);
    file << "{\n  \"lines\": " << stats.lines << ",\n  \"matched\": " << stats.matched << ",\n  \"levels\": {";

    bool first = true;
    for (auto& [level, count] : top(stats.levels, 100)) {
        file << (first ? "" : ",") << "\n    \"" << escapeJson(level) << "\": " << count;
        first = false;
    }

    file << "\n  },\n  \"top_causes\": [";
    first = true;
    for (auto& [cause, count] : top(stats.causes, 5)) {
        file << (first ? "" : ",") << "\n    {\"message\": \"" << escapeJson(cause) << "\", \"count\": " << count << "}";
        first = false;
    }

    file << "\n  ],\n  \"peak_minute\": ";
    Counts peak = top(stats.minutes, 1);
    if (peak.empty()) file << "null";
    else file << "{\"minute\": \"" << peak[0].first << "\", \"errors\": " << peak[0].second << "}";
    file << "\n}\n";
    checkWritten(file, path);
}

inline void saveCsv(const Stats& stats, const string& path) {
    ofstream file(path);
    checkWritten(file, path);
    file << "type,name,count\n";
    file << "total,lines," << stats.lines << "\n";
    file << "total,matched," << stats.matched << "\n";
    for (auto& [level, count] : top(stats.levels, 100)) {
        file << "level," << escapeCsv(level) << "," << count << "\n";
    }
    for (auto& [cause, count] : top(stats.causes, 5)) {
        file << "cause," << escapeCsv(cause) << "," << count << "\n";
    }
    for (auto& [minute, count] : top(stats.minutes, 1)) {
        file << "peak_minute," << escapeCsv(minute) << "," << count << "\n";
    }
    checkWritten(file, path);
}
