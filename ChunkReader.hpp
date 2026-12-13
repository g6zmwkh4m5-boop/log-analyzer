#pragma once
#include <fstream>
#include <string>
#include <vector>
using namespace std;

class ChunkReader {
public:
    ChunkReader(const string& path, size_t chunkSize = 8 * 1024 * 1024)
        : file(path, ios::binary), buffer(chunkSize) {}

    bool isOpen() const { return file.is_open(); }

    bool next(string& block) {
        while (!done) {
            file.read(buffer.data(), buffer.size());
            size_t got = file.gcount();
            tail.append(buffer.data(), got);

            if (got < buffer.size()) {
                done = true;
                block = move(tail);
                tail.clear();
                return !block.empty();
            }

            size_t pos = tail.rfind('\n');
            if (pos == string::npos) continue;

            block = tail.substr(0, pos + 1);
            tail.erase(0, pos + 1);
            return true;
        }
        return false;
    }

private:
    ifstream file;
    vector<char> buffer;
    string tail;
    bool done = false;
};
