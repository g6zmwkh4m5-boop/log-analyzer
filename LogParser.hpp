#pragma once
#include <regex>
#include <string>
#include <string_view>
#include <unordered_map>
using namespace std;

struct Entry {
    string_view time, level, module, text;
};

struct Filter {
    string level, from, to, contains;
    regex pattern;
    bool hasPattern = false;
};

struct Stats {
    long long lines = 0;
    long long matched = 0;
    unordered_map<string, long long> levels;
    unordered_map<string, long long> causes;
    unordered_map<string, long long> minutes;

    void merge(const Stats& other) {
        lines += other.lines;
        matched += other.matched;
        for (auto& [key, value] : other.levels) levels[key] += value;
        for (auto& [key, value] : other.causes) causes[key] += value;
        for (auto& [key, value] : other.minutes) minutes[key] += value;
    }
};

inline bool parseLine(string_view line, Entry& entry) {
    if (line.size() < 23 || line[19] != ' ' || line[20] != '[') return false;
    size_t close = line.find(']', 21);
    if (close == string_view::npos) return false;

    entry.time = line.substr(0, 19);
    entry.level = line.substr(21, close - 21);

    string_view rest = line.substr(close + 1);
    if (!rest.empty() && rest[0] == ' ') rest.remove_prefix(1);

    size_t colon = rest.find(": ");
    if (colon == string_view::npos) {
        entry.module = string_view();
        entry.text = rest;
    } else {
        entry.module = rest.substr(0, colon);
        entry.text = rest.substr(colon + 2);
    }
    return true;
}

inline bool matches(const Entry& entry, string_view line, const Filter& filter) {
    if (!filter.level.empty() && entry.level != filter.level) return false;
    if (!filter.from.empty() && entry.time < filter.from) return false;
    if (!filter.to.empty() && entry.time > filter.to) return false;
    if (!filter.contains.empty() && line.find(filter.contains) == string_view::npos) return false;
    if (filter.hasPattern && !regex_search(line.data(), line.data() + line.size(), filter.pattern)) return false;
    return true;
}

inline string normalize(string_view text) {
    string result;
    for (char c : text) {
        if (c >= '0' && c <= '9') {
            if (result.empty() || result.back() != '#') result += '#';
        } else {
            result += c;
        }
    }
    return result;
}

inline void processBlock(const string& block, const Filter& filter, Stats& stats) {
    string_view data(block);
    while (!data.empty()) {
        size_t end = data.find('\n');
        string_view line = data.substr(0, end);
        data = end == string_view::npos ? string_view() : data.substr(end + 1);

        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty()) continue;
        stats.lines++;

        Entry entry;
        if (!parseLine(line, entry) || !matches(entry, line, filter)) continue;

        stats.matched++;
        stats.levels[string(entry.level)]++;
        if (entry.level == "ERROR") {
            stats.causes[normalize(entry.text)]++;
            stats.minutes[string(entry.time.substr(0, 16))]++;
        }
    }
}
