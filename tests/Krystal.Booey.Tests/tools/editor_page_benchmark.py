"""Sums up what the editor page benchmark wrote, one or more engines or builds side by side.

    python editor_page_benchmark.py old=run1/editor-page-old.csv,run2/editor-page-old.csv new=...

Each name's runs are put together: a figure is the median of the runs' own. All are in milliseconds.
"""
import collections
import csv
import statistics
import sys


def frames_of(path):
    scenes = collections.OrderedDict()
    with open(path, encoding="utf-8") as file:
        for row in csv.DictReader(file):
            if row["scene"] != "settling":
                cost = [float(row[part]) for part in ("update", "paint", "submit")]
                scenes.setdefault(row["scene"], []).append((sum(cost), *cost))
    return scenes


def at(costs, share):
    return sorted(costs)[min(int(len(costs) * share), len(costs) - 1)]


def figures(frames, is_open):
    if is_open:  # The first time is cold; the rest are pages opened after it.
        totals = [frame[0] for frame in frames]
        return {"first time": totals[0], "after that": statistics.median(totals[1:])}
    totals = [frame[0] for frame in frames]
    return {
        "median": statistics.median(totals),
        "95%": at(totals, 0.95),
        "slowest": max(totals),
        "over 16.7": sum(total > 16.7 for total in totals) / len(totals) * 100,
        "update": statistics.median(frame[1] for frame in frames),
        "paint": statistics.median(frame[2] for frame in frames),
        "submit": statistics.median(frame[3] for frame in frames),
    }


def main():
    names = collections.OrderedDict()
    for argument in sys.argv[1:]:
        name, paths = argument.split("=", 1)
        names[name] = [frames_of(path) for path in paths.split(",")]
    for scene in next(iter(names.values()))[0]:
        print(scene)
        for name, runs in names.items():
            each = [figures(run[scene], scene.startswith("open")) for run in runs]
            line = "  ".join(f"{key} {statistics.median(one[key] for one in each):7.2f}" for key in each[0])
            print(f"  {name:12} {line}")


if __name__ == "__main__":
    main()
