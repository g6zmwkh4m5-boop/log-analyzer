# log-analyzer

Multithreaded CLI tool for filtering and summarizing large log files.

Log format: `2026-12-13 14:05:01 [ERROR] module: message`

## Build

    cmake -B build
    cmake --build build

## Usage

    ./log_analyzer --input app.log --level ERROR --pattern "Timeout|Connection refused" --threads 4 --out report.json

| Option | Description |
|---|---|
| `--input` | log file (required) |
| `--level` | INFO, WARN, ERROR |
| `--from`, `--to` | time window, e.g. `"2026-12-13 14:00:00"` |
| `--contains` | fast substring filter |
| `--pattern` | regex filter |
| `--threads` | worker threads (default: CPU count) |
| `--out` | `.json` or `.csv` report |

## Notes

- `Lines` counts all non-empty lines in the file, before any filters. `Matched` counts lines that pass every filter.
- Top causes and the peak minute are built only from lines with level `ERROR`.
- Digits in messages are replaced with `#`, so `Timeout after 5s` and `Timeout after 9s` are one cause. This also turns `1.2.3` into `#.#.#`.
- `--out` must end with `.json` or `.csv`.

## Test data

    python3 scripts/generate_logs.py 500 test.log
