"""Compare GCC or Clang Release builds using the same benchmark workloads."""

import csv
from pathlib import Path
import re
import subprocess


ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "build" / "benchmark-compare"
OPTIONS = ("O2", "O3", "Os")
ROW = re.compile(r"(\w+\.\w+)\s+(\d+\.\d+) ns/op\s+\(n=(\d+), ([^,]+),")


def measure(option):
    directory = OUTPUT / option
    subprocess.run([
        "cmake", "-S", ROOT, "-B", directory, "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_C_FLAGS_RELEASE=-{option} -DNDEBUG",
        "-DBUILD_TESTING=ON", "-DBUILD_SHARED_LIBS=OFF", "-DLWC_BUILD_BENCHMARKS=ON",
        "-DLWC_ENABLE_SANITIZERS=OFF", "-DLWC_ENABLE_COVERAGE=OFF",
    ], check=True)
    subprocess.run([
        "cmake", "--build", directory, "--config", "Release", "--target", "benchmarks",
    ], check=True)

    log = directory / "results.log"
    with log.open("w", encoding="utf-8") as output:
        result = subprocess.run([
            "ctest", "--test-dir", directory, "-C", "Release", "-L", "^benchmark$", "-V",
        ], stdout=output, stderr=subprocess.STDOUT)
    if result.returncode != 0:
        raise SystemExit(f"Benchmark failed. See {log}")

    measurements = {}
    for line in log.read_text(encoding="utf-8").splitlines():
        if "ns/op" not in line:
            continue
        match = ROW.search(line)
        if match is None:
            raise SystemExit(f"Unrecognized measurement in {log} on line {line}")
        operation, timing, count, scenario = match.groups()
        key = (operation, count, scenario)
        if key in measurements:
            raise SystemExit(f"Duplicate measurement for {key} in {log}")
        measurements[key] = timing
    if not measurements:
        raise SystemExit(f"No measurements in {log}")
    return measurements


def main():
    runs = [measure(option) for option in OPTIONS]
    for run in runs[1:]:
        if run.keys() != runs[0].keys():
            raise SystemExit("Benchmark cases differ across builds")

    report = OUTPUT / "results.csv"
    with report.open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output)
        columns = [f"{option}_ns_per_op" for option in OPTIONS]
        writer.writerow(["operation", "items", "scenario", *columns])
        for key in runs[0]:
            writer.writerow([*key, *[run[key] for run in runs]])
    print(f"Wrote {len(runs[0])} comparisons to {report}")


if __name__ == "__main__":
    main()
