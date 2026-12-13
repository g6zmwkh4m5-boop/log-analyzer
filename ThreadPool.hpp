#pragma once
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include "ChunkReader.hpp"
#include "LogParser.hpp"
using namespace std;

class BlockQueue {
public:
    explicit BlockQueue(size_t limit) : limit(limit) {}

    void push(string block) {
        unique_lock lock(mtx);
        notFull.wait(lock, [&] { return items.size() < limit; });
        items.push(move(block));
        notEmpty.notify_one();
    }

    bool pop(string& block) {
        unique_lock lock(mtx);
        notEmpty.wait(lock, [&] { return !items.empty() || closed; });
        if (items.empty()) return false;
        block = move(items.front());
        items.pop();
        notFull.notify_one();
        return true;
    }

    void close() {
        {
            lock_guard lock(mtx);
            closed = true;
        }
        notEmpty.notify_all();
    }

private:
    queue<string> items;
    mutex mtx;
    condition_variable notEmpty, notFull;
    size_t limit;
    bool closed = false;
};

inline Stats analyze(ChunkReader& reader, const Filter& filter, int threads) {
    BlockQueue blocks(threads * 2);
    vector<Stats> results(threads);
    vector<thread> workers;

    for (int i = 0; i < threads; i++) {
        workers.emplace_back([&, i] {
            string block;
            while (blocks.pop(block)) processBlock(block, filter, results[i]);
        });
    }

    string block;
    while (reader.next(block)) blocks.push(move(block));
    blocks.close();

    for (auto& worker : workers) worker.join();

    Stats total;
    for (auto& result : results) total.merge(result);
    return total;
}
