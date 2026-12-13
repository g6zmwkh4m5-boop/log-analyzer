import random
import sys
from datetime import datetime, timedelta

size_mb = int(sys.argv[1]) if len(sys.argv) > 1 else 500
path = sys.argv[2] if len(sys.argv) > 2 else "test.log"

levels = ["INFO"] * 70 + ["WARN"] * 20 + ["ERROR"] * 10
modules = ["auth", "db", "api", "cache", "scheduler"]
messages = [
    "Request handled in {}ms",
    "User {} logged in",
    "Cache hit for key {}",
    "Slow query detected, took {}ms",
    "Retrying operation, attempt {}",
]
errors = [
    "Timeout after {}s",
    "Connection refused by host {}",
    "Null pointer in worker {}",
    "Disk quota exceeded for user {}",
]

now = datetime(2026, 12, 1)
limit = size_mb * 1024 * 1024
written = 0

with open(path, "w") as file:
    while written < limit:
        lines = []
        for _ in range(10000):
            now += timedelta(milliseconds=random.randint(1, 30))
            level = random.choice(levels)
            text = random.choice(errors if level == "ERROR" else messages)
            module = random.choice(modules)
            lines.append(f"{now:%Y-%m-%d %H:%M:%S} [{level}] {module}: {text.format(random.randint(1, 9999))}")
        data = "\n".join(lines) + "\n"
        file.write(data)
        written += len(data)
