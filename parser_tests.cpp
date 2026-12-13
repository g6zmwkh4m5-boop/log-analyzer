#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "ChunkReader.hpp"
#include "CliParser.hpp"
#include "LogParser.hpp"
#include "Report.hpp"
#include "ThreadPool.hpp"
using namespace std;

bool parse(vector<string> args, Options& options, string& error) {
    vector<char*> argv;
    for (auto& arg : args) argv.push_back(arg.data());
    return parseArgs(argv.size(), argv.data(), options, error);
}

void testParseLine() {
    Entry entry;
    assert(parseLine("2026-12-13 14:05:01 [ERROR] db: Timeout after 30s", entry));
    assert(entry.level == "ERROR");
    assert(entry.module == "db");
    assert(entry.text == "Timeout after 30s");
    assert(parseLine("2026-12-13 14:05:01 [INFO] no module here", entry));
    assert(entry.module.empty());
    assert(!parseLine("", entry));
    assert(!parseLine("this is not a log line at all", entry));
    assert(!parseLine("2026-12-13 14:05:01 [ERROR no bracket", entry));
}

void testChunkBoundary() {
    string content = "line one\nline two\n\nline three\nlast without newline";
    ofstream("chunk_test.log", ios::binary) << content;

    ChunkReader reader("chunk_test.log", 7);
    vector<string> blocks;
    string block, joined;
    while (reader.next(block)) {
        blocks.push_back(block);
        joined += block;
    }

    assert(joined == content);
    for (size_t i = 0; i + 1 < blocks.size(); i++) assert(blocks[i].back() == '\n');
    remove("chunk_test.log");
}

void testEmptyAndMissingFile() {
    ofstream("empty_test.log").close();
    ChunkReader empty("empty_test.log");
    assert(empty.isOpen());
    Stats stats = analyze(empty, Filter(), 2);
    assert(stats.lines == 0 && stats.matched == 0);
    remove("empty_test.log");

    ChunkReader missing("no_such_file.log");
    assert(!missing.isOpen());
}

void testProcessBlock() {
    string block = "2026-12-13 14:05:01 [ERROR] db: Timeout 5\n"
                   "2026-12-13 14:05:02 [INFO] api: ok\r\n"
                   "\n"
                   "garbage\n"
                   "2026-12-13 14:05:03 [ERROR] db: Timeout 7";
    Filter filter;
    filter.level = "ERROR";
    Stats stats;
    processBlock(block, filter, stats);

    assert(stats.lines == 4);
    assert(stats.matched == 2);
    assert(stats.causes["Timeout #"] == 2);
    assert(stats.minutes["2026-12-13 14:05"] == 2);
}

void testFilters() {
    string block = "2026-12-13 14:00:00 [ERROR] db: Timeout\n"
                   "2026-12-13 15:00:00 [ERROR] db: Connection refused\n"
                   "2026-12-13 16:00:00 [WARN] api: slow\n";
    Filter window;
    window.from = "2026-12-13 14:30:00";
    window.to = "2026-12-13 15:30:00";
    Stats a;
    processBlock(block, window, a);
    assert(a.matched == 1);

    Filter regexFilter;
    regexFilter.pattern = regex("Timeout|slow");
    regexFilter.hasPattern = true;
    Stats b;
    processBlock(block, regexFilter, b);
    assert(b.matched == 2);

    Filter text;
    text.contains = "refused";
    Stats c;
    processBlock(block, text, c);
    assert(c.matched == 1);
}

void testArgs() {
    string error;
    Options options;
    assert(parse({"app", "--input", "a.log", "--threads", "3", "--level", "ERROR"}, options, error));
    assert(options.threads == 3 && options.filter.level == "ERROR");

    options = Options();
    assert(parse({"app", "--help"}, options, error) && options.help);

    assert(!parse({"app", "--input"}, options = Options(), error));
    assert(error == "Missing value for --input");
    assert(!parse({"app"}, options = Options(), error));
    assert(!parse({"app", "--input", "a.log", "--threads", "abc"}, options = Options(), error));
    assert(!parse({"app", "--input", "a.log", "--threads", "0"}, options = Options(), error));
    assert(!parse({"app", "--input", "a.log", "--threads", "99999999999"}, options = Options(), error));
    assert(!parse({"app", "--input", "a.log", "--from", "yesterday"}, options = Options(), error));
    assert(!parse({"app", "--input", "a.log", "--bogus", "1"}, options = Options(), error));
    assert(error == "Unknown argument: --bogus");
}

void testEscape() {
    assert(escapeJson("a\"b\\c\nd") == "a\\\"b\\\\c d");
    assert(escapeCsv("a\"b,c") == "\"a\"\"b,c\"");
}

int main() {
    testParseLine();
    testChunkBoundary();
    testEmptyAndMissingFile();
    testProcessBlock();
    testFilters();
    testArgs();
    testEscape();
    cout << "all tests passed\n";
}
