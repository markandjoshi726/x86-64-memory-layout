"""Validate the full set of runs, then report medians in ns per visit."""
import csv
import sys
from statistics import median

sizes = [4**k for k in range(5, 11)]
links = {"pointer": 16, "index": 8}
samples = {}
with open(sys.argv[1], newline="") as stream:
    for row in csv.DictReader(stream):
        n = int(row["nodes"])
        link = row["link"]
        trial = int(row["round"])
        key = (n, link, trial)
        steps = int(row["steps"])
        elapsed = int(row["elapsed_ns"])
        if (key in samples or n not in sizes or link not in links
                or not 1 <= trial <= 10 or int(row["node_bytes"]) != links[link]
                or steps != 2**20 or elapsed <= 0
                or int(row["checksum"]) != steps * (n - 1) // 2):
            raise ValueError(f"Invalid or duplicate sample: {key}")
        samples[key] = elapsed / steps
if len(samples) != len(sizes) * len(links) * 10:
    raise ValueError("Incomplete run")

print("| Nodes | Pointer (ns/visit) | Index (ns/visit) |")
print("| ---: | ---: | ---: |")
for n in sizes:
    times = [median(samples[n, link, i] for i in range(1, 11)) for link in links]
    print(f"| {n:,} | {times[0]:.2f} | {times[1]:.2f} |")
