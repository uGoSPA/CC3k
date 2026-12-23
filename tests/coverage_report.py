#!/usr/bin/env python3
"""Aggregate GCC gcov JSON coverage across translation units for src/ files."""

import json
import os
import subprocess
import sys


def normalize_src_path(raw_path):
    norm = os.path.normpath(raw_path)
    marker = os.sep + "src" + os.sep
    if marker in norm:
        return "src/" + norm.split(marker, 1)[1].replace(os.sep, "/")
    if norm.startswith("src" + os.sep):
        return norm.replace(os.sep, "/")
    return None


def collect_coverage(objects):
    # Map src_rel_path -> {line_no: total_hits} and {func_key: total_hits}
    line_hits = {}
    func_hits = {}

    for obj in objects:
        proc = subprocess.run(
            ["gcov", "--json-format", "--stdout", obj],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True,
            check=False,
        )
        if proc.returncode != 0:
            sys.stderr.write(f"gcov failed for {obj}: {proc.stderr}\n")
            sys.exit(proc.returncode)

        for raw_line in proc.stdout.splitlines():
            raw_line = raw_line.strip()
            if not raw_line:
                continue
            payload = json.loads(raw_line)
            for file_entry in payload.get("files", []):
                rel = normalize_src_path(file_entry.get("file", ""))
                if not rel:
                    continue

                lines_map = line_hits.setdefault(rel, {})
                for line_info in file_entry.get("lines", []):
                    ln = line_info["line_number"]
                    cnt = line_info["count"]
                    lines_map[ln] = lines_map.get(ln, 0) + cnt

                funcs_map = func_hits.setdefault(rel, {})
                for fn_info in file_entry.get("functions", []):
                    key = (fn_info.get("start_line", 0), fn_info.get("name", ""))
                    cnt = fn_info.get("execution_count", 0)
                    funcs_map[key] = funcs_map.get(key, 0) + cnt

    return line_hits, func_hits


def main():
    args = sys.argv[1:]
    show_uncovered = False
    min_line_pct = None
    objects = []

    i = 0
    while i < len(args):
        if args[i] == "--uncovered":
            show_uncovered = True
            i += 1
        elif args[i] == "--min-line" and i + 1 < len(args):
            min_line_pct = float(args[i + 1])
            i += 2
        else:
            objects.append(args[i])
            i += 1

    if not objects:
        sys.stderr.write("Usage: coverage_report.py [--uncovered] [--min-line PCT] <obj...>\n")
        sys.exit(2)

    line_hits, func_hits = collect_coverage(objects)

    total_lines_cov = 0
    total_lines = 0
    total_funcs_cov = 0
    total_funcs = 0

    print("\n=== Code Coverage Summary (src/) ===")
    print(f"  {'File':<28} {'Lines':>17}   {'Functions':>15}")
    print("  " + "-" * 64)

    for rel in sorted(line_hits.keys()):
        lmap = line_hits[rel]
        fmap = func_hits.get(rel, {})
        l_tot = len(lmap)
        l_cov = sum(1 for c in lmap.values() if c > 0)
        f_tot = len(fmap)
        f_cov = sum(1 for c in fmap.values() if c > 0)

        if l_tot == 0:
            continue

        total_lines_cov += l_cov
        total_lines += l_tot
        total_funcs_cov += f_cov
        total_funcs += f_tot

        l_pct = 100.0 * l_cov / l_tot
        f_pct = 100.0 * f_cov / f_tot if f_tot else 100.0
        print(
            f"  {rel:<28} {l_cov:4d}/{l_tot:<4d} ({l_pct:5.1f}%)   "
            f"{f_cov:3d}/{f_tot:<3d} ({f_pct:5.1f}%)"
        )

        if show_uncovered:
            missing = sorted(ln for ln, c in lmap.items() if c == 0)
            if missing:
                preview = ", ".join(str(n) for n in missing[:24])
                suffix = " ..." if len(missing) > 24 else ""
                print(f"      uncovered lines: {preview}{suffix}")

    overall_lines = 100.0 * total_lines_cov / total_lines if total_lines else 100.0
    overall_funcs = 100.0 * total_funcs_cov / total_funcs if total_funcs else 100.0
    print("  " + "-" * 64)
    print(
        f"  {'TOTAL':<28} {total_lines_cov:4d}/{total_lines:<4d} ({overall_lines:5.1f}%)   "
        f"{total_funcs_cov:3d}/{total_funcs:<3d} ({overall_funcs:5.1f}%)\n"
    )

    if min_line_pct is not None and overall_lines < min_line_pct:
        sys.stderr.write(
            f"Coverage {overall_lines:.1f}% is below threshold {min_line_pct:.1f}%\n"
        )
        sys.exit(1)


if __name__ == "__main__":
    main()
