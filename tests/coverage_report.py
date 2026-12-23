#!/usr/bin/env python3
"""Aggregate gcov coverage across translation units for src/ files.

Supports both GNU gcov (--json-format --stdout) and LLVM/Apple gcov (--stdout).
"""

import json
import os
import subprocess
import sys


def normalize_src_path(raw_path, root_dir):
    if not raw_path:
        return None
    abs_path = os.path.normpath(
        raw_path if os.path.isabs(raw_path) else os.path.join(root_dir, raw_path)
    )
    rel = os.path.relpath(abs_path, root_dir).replace(os.sep, "/")
    if rel.startswith("src/"):
        return rel
    return None


def supports_json_format():
    proc = subprocess.run(
        ["gcov", "--help"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        universal_newlines=True,
        check=False,
    )
    return "--json-format" in (proc.stdout + proc.stderr)


def collect_coverage_json(objects, root_dir):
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
                rel = normalize_src_path(file_entry.get("file", ""), root_dir)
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


def collect_coverage_text(objects, root_dir):
    """Fallback parser using standard `gcov --stdout` text output (works on Apple/LLVM gcov)."""
    line_hits = {}

    for obj in objects:
        obj_dir = os.path.dirname(obj)
        gcno = os.path.splitext(obj)[0] + ".gcno"
        target = gcno if os.path.exists(gcno) else obj
        cmd = ["gcov", "--stdout"]
        if obj_dir:
            cmd += ["-o", obj_dir]
        cmd.append(target)

        proc = subprocess.run(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True,
            check=False,
        )
        if proc.returncode != 0:
            sys.stderr.write(f"gcov failed for {obj}: {proc.stderr}\n")
            sys.exit(proc.returncode)

        current_rel = None
        for line in proc.stdout.splitlines():
            parts = line.split(":", 2)
            if len(parts) < 3:
                continue
            count_str = parts[0].strip()
            line_num_str = parts[1].strip()
            text = parts[2].strip()

            if not line_num_str.isdigit():
                continue
            line_num = int(line_num_str)

            if line_num == 0:
                if text.startswith("Source:"):
                    current_rel = normalize_src_path(text.split(":", 1)[1].strip(), root_dir)
                continue

            if current_rel is None or count_str == "-":
                continue

            lines_map = line_hits.setdefault(current_rel, {})
            if count_str.startswith("#") or count_str.startswith("=") or count_str.startswith("$"):
                lines_map.setdefault(line_num, 0)
            else:
                cleaned = count_str.rstrip("*")
                if cleaned.isdigit():
                    lines_map[line_num] = lines_map.get(line_num, 0) + int(cleaned)

    return line_hits, None


def main():
    args = sys.argv[1:]
    show_uncovered = False
    force_text = False
    min_line_pct = None
    objects = []

    i = 0
    while i < len(args):
        if args[i] == "--uncovered":
            show_uncovered = True
            i += 1
        elif args[i] == "--text":
            force_text = True
            i += 1
        elif args[i] == "--min-line" and i + 1 < len(args):
            min_line_pct = float(args[i + 1])
            i += 2
        else:
            objects.append(args[i])
            i += 1

    if not objects:
        sys.stderr.write(
            "Usage: coverage_report.py [--uncovered] [--text] [--min-line PCT] <obj...>\n"
        )
        sys.exit(2)

    root_dir = os.getcwd()
    if not force_text and supports_json_format():
        line_hits, func_hits = collect_coverage_json(objects, root_dir)
    else:
        line_hits, func_hits = collect_coverage_text(objects, root_dir)

    has_funcs = func_hits is not None
    total_lines_cov = 0
    total_lines = 0
    total_funcs_cov = 0
    total_funcs = 0

    print("\n=== Code Coverage Summary (src/) ===")
    if has_funcs:
        print(f"  {'File':<28} {'Lines':>17}   {'Functions':>15}")
        print("  " + "-" * 64)
    else:
        print(f"  {'File':<28} {'Lines':>17}")
        print("  " + "-" * 47)

    for rel in sorted(line_hits.keys()):
        lmap = line_hits[rel]
        l_tot = len(lmap)
        l_cov = sum(1 for c in lmap.values() if c > 0)
        if l_tot == 0:
            continue

        total_lines_cov += l_cov
        total_lines += l_tot
        l_pct = 100.0 * l_cov / l_tot

        if has_funcs:
            fmap = func_hits.get(rel, {})
            f_tot = len(fmap)
            f_cov = sum(1 for c in fmap.values() if c > 0)
            total_funcs_cov += f_cov
            total_funcs += f_tot
            f_pct = 100.0 * f_cov / f_tot if f_tot else 100.0
            print(
                f"  {rel:<28} {l_cov:4d}/{l_tot:<4d} ({l_pct:5.1f}%)   "
                f"{f_cov:3d}/{f_tot:<3d} ({f_pct:5.1f}%)"
            )
        else:
            print(f"  {rel:<28} {l_cov:4d}/{l_tot:<4d} ({l_pct:5.1f}%)")

        if show_uncovered:
            missing = sorted(ln for ln, c in lmap.items() if c == 0)
            if missing:
                preview = ", ".join(str(n) for n in missing[:24])
                suffix = " ..." if len(missing) > 24 else ""
                print(f"      uncovered lines: {preview}{suffix}")

    overall_lines = 100.0 * total_lines_cov / total_lines if total_lines else 100.0
    if has_funcs:
        overall_funcs = 100.0 * total_funcs_cov / total_funcs if total_funcs else 100.0
        print("  " + "-" * 64)
        print(
            f"  {'TOTAL':<28} {total_lines_cov:4d}/{total_lines:<4d} ({overall_lines:5.1f}%)   "
            f"{total_funcs_cov:3d}/{total_funcs:<3d} ({overall_funcs:5.1f}%)\n"
        )
    else:
        print("  " + "-" * 47)
        print(f"  {'TOTAL':<28} {total_lines_cov:4d}/{total_lines:<4d} ({overall_lines:5.1f}%)\n")

    if min_line_pct is not None and overall_lines < min_line_pct:
        sys.stderr.write(
            f"Coverage {overall_lines:.1f}% is below threshold {min_line_pct:.1f}%\n"
        )
        sys.exit(1)


if __name__ == "__main__":
    main()
