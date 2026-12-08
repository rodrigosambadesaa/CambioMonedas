#!/usr/bin/env python3
"""Report source-file correspondence and physical line counts across all ports.

Ratios are diagnostics, not proof of missing functionality. Shared modules and
language-native equivalents are explicitly identified; missing files are visible.
No source files are modified and the script uses only the Python standard library.
"""
import argparse
from pathlib import Path
import subprocess
import math

# Each entry lists one C file and the possible corresponding modules in each port.
# Alternatives are ordered: prefer a separately extracted module over a combined file.
MODULES = [
    ("main.c", ("main.cpp",), ("ProgVorazCs.Console/Program.cs",)),
    ("inventory_cli.h", ("main.cpp",), ("ProgVorazCs.Console/Program.cs",)),
    ("app_console.c", ("app_console.cpp",), ("ProgVorazCs.Console/app_console.cs",)),
    ("coin_range.h", ("coin_range.h",), ("ProgVorazCs.Core/CoinRange.cs",)),
    ("console_text.h", ("console_text.h",), ("ProgVorazCs.Core/TextKey.cs",)),
    ("tests/test_coin_range.c", ("tests/test_coin_range.cpp",), ("ProgVorazCs.Tests/CoinRangeTests.cs",)),
    ("app_console.h", ("app_console.h",), ("ProgVorazCs.Console/app_console.cs",)),
    ("algoritmo_cambio.c", ("algoritmo_cambio.cpp",), ("ProgVorazCs.Core/EnhancedChangeEngine.cs",)),
    ("change_dp.h", ("change_dp.h",), ("ProgVorazCs.Core/DynamicChangeEngine.cs",)),
    ("tests/test_change_dp.c", ("tests/test_change_dp.cpp",), ("ProgVorazCs.Tests/DynamicChangeTests.cs",)),
    ("change_small.h", ("change_small.h",), ("ProgVorazCs.Core/SmallChangeEngine.cs",)),
    ("tests/test_change_small.c", ("tests/test_change_small.cpp",), ("ProgVorazCs.Tests/SmallChangeTests.cs",)),
    ("algoritmo_cambio.h", ("algoritmo_cambio.h",), ("ProgVorazCs.Core/EnhancedChangeEngine.cs",)),
    ("bigint.c", ("bigint.cpp",), ("ProgVorazCs.Core/BigIntArithmetic.cs",)),
    ("bigint_decimal_impl.h", ("bigint_decimal_impl.h",), ("ProgVorazCs.Core/BigIntArithmetic.cs",)),
    ("monetary_vector.h", ("monetary_vector.h",), ("ProgVorazCs.Core/BigIntArithmetic.cs",)),
    ("tests/test_monetary_vector.c", ("tests/test_monetary_vector.cpp",), ("ProgVorazCs.Tests/MonetaryVectorTests.cs",)),
    ("bigint.h", ("bigint.h",), ("ProgVorazCs.Core/BigIntArithmetic.cs",)),
    ("batch_cli.c", ("batch_cli.cpp",), ("ProgVorazCs.Core/BatchCli.cs",)),
    ("batch_cli.h", ("batch_cli.h",), ("ProgVorazCs.Core/BatchCli.cs",)),
    ("server_http.c", ("server_http.cpp",), ("ProgVorazCs.Core/LocalHttpServer.cs",)),
    ("server_http.h", ("server_http.h",), ("ProgVorazCs.Core/LocalHttpServer.cs",)),
    ("http_request_parser.h", ("http_request_parser.h",), ("ProgVorazCs.Core/HttpRequestParser.cs",)),
    ("moneda_gestion.c", ("moneda_gestion.cpp",), ("ProgVorazCs.Core/CurrencyRepository.cs",)),
    ("stock_text_reader.h", ("stock_text_reader.h",), ("ProgVorazCs.Core/StockTextReader.cs",)),
    ("moneda_gestion.h", ("moneda_gestion.h",), ("ProgVorazCs.Core/CurrencyData.cs",)),
    ("exchange_api.c", ("exchange_api.cpp",), ("ProgVorazCs.Core/ExchangeRates.cs",)),
    ("exchange_api.h", ("exchange_api.h",), ("ProgVorazCs.Core/ExchangeRates.cs",)),
    ("csv_io.c", ("csv_io.cpp",), ("ProgVorazCs.Core/CsvIo.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("csv_field_escape.h", ("csv_field_escape.h",), ("ProgVorazCs.Core/CsvIo.cs",)),
    ("tests/test_csv_io.c", ("tests/test_csv_io.cpp",), ("ProgVorazCs.Tests/CsvIoTests.cs",)),
    ("tests/test_locale.c", ("tests/test_locale.cpp",), ("ProgVorazCs.Tests/LocaleTests.cs",)),
    ("csv_io.h", ("csv_io.h",), ("ProgVorazCs.Core/CsvIo.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("json_io.c", ("json_io.cpp",), ("ProgVorazCs.Core/JsonIo.cs",)),
    ("json_io.h", ("json_io.h",), ("ProgVorazCs.Core/JsonIo.cs",)),
    ("gui_launcher.c", ("gui_launcher.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_launcher.h", ("gui_launcher.h",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_portable.c", ("gui_portable.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_window.c", ("gui_window.cpp",), ("ProgVorazCs.Gui/Form1.cs",)),
    ("vector_dinamico.c", ("vector_dinamico.cpp",), ()),
    ("vector_dinamico.h", ("vector_dinamico.h",), ()),
    ("logger.c", ("logger.cpp",), ("ProgVorazCs.Core/DiagnosticLogger.cs",)),
    ("logger_escape.h", ("logger_escape.h",), ("ProgVorazCs.Core/DiagnosticLogger.cs",)),
    ("logger.h", ("logger.h",), ("ProgVorazCs.Core/DiagnosticLogger.cs",)),
    ("progvoraz_locale.c", ("progvoraz_locale.cpp",), ("ProgVorazCs.Core/ProgVorazLocale.cs",)),
    ("progvoraz_locale.h", ("progvoraz_locale.h",), ("ProgVorazCs.Core/ProgVorazLocale.cs",)),
    ("tests/test_algorithm_boundary_oracle.c", ("tests/test_algorithm_boundary_oracle.cpp",),
     ("ProgVorazCs.Tests/AlgorithmBoundaryOracle.cs",)),
    ("tests/test_bigint_single_coin.c", ("tests/test_bigint_single_coin.cpp",),
     ("ProgVorazCs.Tests/BigIntSingleCoinTests.cs",)),
    ("change_preview.h", ("change_preview.h",), ("ProgVorazCs.Core/ChangePreview.cs",)),
    ("tests/test_stock_precision.c", ("tests/test_stock_precision.cpp",),
     ("ProgVorazCs.Tests/StockPrecisionTests.cs",)),
    ("tests/logger_escape_contract.h", ("tests/logger_escape_contract.h",),
     ("ProgVorazCs.Tests/DiagnosticLoggerTests.cs",)),
    ("tests/test_logger.c", ("tests/test_logger.cpp",), ("ProgVorazCs.Tests/DiagnosticLoggerTests.cs",)),
]


# Separate logical groups from the individual-file targets. A port may split
# a C module across implementation files rather than duplicating headers.
# Each group counts distinct files exactly once, not every fallback candidate.
GROUPS = [
    ("Entry point and CLI dispatch", ("main.c", "inventory_cli.h"),
     ("main.cpp", "portable_cli.h"),
     ("ProgVorazCs.Console/Program.cs",)),
    # C keeps persistence/export orchestration in moneda_gestion.c, while
    # C++ and C# distribute the same contract across their dispatcher and
    # JSON/service modules. Keep the complete operational group visible.
    ("Inventory persistence and exports",
     ("moneda_gestion.c", "moneda_gestion.h", "json_io.c", "json_io.h", "stock_text_reader.h", "main.c"),
     ("moneda_gestion.cpp", "moneda_gestion.h", "json_io.cpp", "json_io.h", "stock_text_reader.h", "main.cpp"),
     ("ProgVorazCs.Core/CurrencyRepository.cs", "ProgVorazCs.Core/StockLedger.cs",
      "ProgVorazCs.Core/JsonIo.cs", "ProgVorazCs.Core/PortableServices.cs",
      "ProgVorazCs.Console/Program.cs")),
    ("Currency repository and inventory", ("moneda_gestion.c", "moneda_gestion.h", "stock_text_reader.h"),
     ("moneda_gestion.cpp", "moneda_gestion.h", "stock_text_reader.h"),
     ("ProgVorazCs.Core/CurrencyRepository.cs", "ProgVorazCs.Core/StockLedger.cs",
      "ProgVorazCs.Core/CurrencyData.cs", "ProgVorazCs.Core/StockTextReader.cs")),
    ("Arbitrary precision and array ownership", ("bigint.c", "bigint.h", "bigint_decimal_impl.h"),
     ("bigint.cpp", "bigint.h", "bigint_decimal_impl.h"),
     ("ProgVorazCs.Core/BigIntArithmetic.cs",)),
    ("Diagnostic logging", ("logger.c", "logger.h", "logger_escape.h"),
     ("logger.cpp", "logger.h", "logger_escape.h"),
     ("ProgVorazCs.Core/DiagnosticLogger.cs",)),
    ("Exchange rates", ("exchange_api.c", "exchange_api.h"),
     ("exchange_api.cpp", "exchange_api.h"),
     ("ProgVorazCs.Core/ExchangeRates.cs", "ProgVorazCs.Core/ExactExchangeRate.cs")),
    ("Change computation", ("algoritmo_cambio.c", "algoritmo_cambio.h", "change_preview.h", "change_small.h", "change_dp.h"),
     ("algoritmo_cambio.cpp", "algoritmo_cambio.h", "change_preview.h", "change_small.h", "change_dp.h"),
     ("ProgVorazCs.Core/EnhancedChangeEngine.cs", "ProgVorazCs.Core/ChangeCalculator.cs",
      "ProgVorazCs.Core/ChangePreview.cs", "ProgVorazCs.Core/SpecificExchange.cs",
      "ProgVorazCs.Core/SmallChangeEngine.cs", "ProgVorazCs.Core/DynamicChangeEngine.cs")),
    ("Console and shared input parsing", ("app_console.c", "app_console.h", "coin_range.h", "console_text.h"),
     ("app_console.cpp", "app_console.h", "coin_range.h", "console_text.h"),
     ("ProgVorazCs.Console/app_console.cs", "ProgVorazCs.Core/CoinRange.cs", "ProgVorazCs.Core/TextKey.cs")),
    ("Portable terminal interface", ("gui_portable.c",),
     ("gui_portable.cpp",),
     ("ProgVorazCs.Console/gui_portable.cs",)),
    ("Native window interface", ("gui_window.c",),
     ("gui_window.cpp",),
     ("ProgVorazCs.Gui/Form1.cs", "ProgVorazCs.Gui/Form1.Designer.cs",
      "ProgVorazCs.Gui/Program.cs")),
    # The batch contract is intentionally split across the native dispatcher\n    # and the batch implementation in C++/C#, so compare the complete group.\n    ("Batch processing", ("batch_cli.c", "batch_cli.h"),\n     ("main.cpp", "batch_cli.cpp", "batch_cli.h"),\n     ("ProgVorazCs.Console/Program.cs", "ProgVorazCs.Core/BatchCli.cs",\n      "ProgVorazCs.Core/PortableServices.cs")),
    ("HTTP service", ("server_http.c", "server_http.h", "http_request_parser.h"),
     ("server_http.cpp", "server_http.h", "http_request_parser.h"),
     ("ProgVorazCs.Core/LocalHttpServer.cs", "ProgVorazCs.Core/HttpRequestParser.cs")),
]


# Modules deliberately maintained byte-identically in the native ports.
# An optional gate is available for matched revisions; normal CI reports
# drift rather than rejecting a coordinated change while one PR is pending.
NATIVE_EXACT = (
    "algoritmo_cambio.h", "bigint_decimal_impl.h", "change_preview.h",
    "http_request_parser.h", "logger_escape.h", "progvoraz_locale.h",
    "stock_text_reader.h", "vector_dinamico.c", "vector_dinamico.h",
    "tests/benchmark_bigint_division.c", "tests/bigint_oracle_cli.c",
    "tests/logger_escape_contract.h", "tests/test_bigint_allocations.c",
    "tests/test_stock_precision.c", "tests/test_vector_dinamico.c",
    "tests/test_algorithm_boundary_oracle.c", "tests/test_bigint_single_coin.c",
    "progvoraz_locale.c", "tests/test_locale.c", "csv_field_escape.h", "tests/test_csv_io.c",
    "monetary_vector.h", "tests/test_monetary_vector.c", "app_console.h",
    "change_small.h", "tests/test_change_small.c", "change_dp.h", "tests/test_change_dp.c",
    "coin_range.h", "console_text.h", "tests/test_coin_range.c",
)


def byte_relation(reference_root, reference, candidate_root, candidate):
    """Distinguish matching byte counts from matching file contents."""
    if reference is None or candidate is None:
        return "MISSING"
    if reference[2] != candidate[2]:
        return "DIFFERENT_SIZE"
    if (reference_root / reference[0]).read_bytes() == (candidate_root / candidate[0]).read_bytes():
        return "IDENTICAL"
    return "SAME_SIZE"


def exact_native_comparison(c_root, cpp_root, paths=NATIVE_EXACT):
    for name in paths:
        candidate = counterpart_candidates(name)[0]
        yield name, byte_relation(c_root, measure(c_root, (name,)),
                                  cpp_root, measure(cpp_root, candidate))



def measure_group(root, names):
    """Report each distinct path, even when a group is incomplete."""
    present = []
    missing = []
    for name in dict.fromkeys(names):
        result = measure(root, (name,))
        if result is None:
            missing.append(name)
        else:
            present.append(result)
    return present, missing


def group_cell(group, reference_lines=None):
    present, missing = group
    lines = sum(item[1] for item in present)
    size = sum(item[2] for item in present)
    percent = f"; {lines / reference_lines * 100:.1f}%" if reference_lines else ""
    files = ", ".join(f"`{item[0]}`" for item in present)
    absent = "; missing: " + ", ".join(f"`{name}`" for name in missing) if missing else ""
    return f"{lines:,} lines; {size:,} bytes{percent} — {files}{absent}"


def revision(root):
    return subprocess.check_output(
        ["git", "-C", str(root), "rev-parse", "HEAD"], text=True
    ).strip()


def measure(root, names):
    for name in names:
        file = root / name
        if file.is_file():
            data = file.read_bytes()
            return name, len(data.splitlines()), len(data)
    return None


def cell(measurement, reference=None):
    if measurement is None:
        return "Not mapped / missing"
    name, lines, size = measurement
    suffix = f"; {lines / reference[1] * 100:.0f}% lines; {size / reference[2] * 100:.0f}% bytes" if reference and reference[1] and reference[2] else ""
    return f"`{name}` ({lines:,} lines; {size:,} bytes{suffix})"


def tracked_files(root):
    """Enumerate all tracked paths, including documentation and configuration."""
    output = subprocess.check_output(
        ["git", "-C", str(root), "ls-files", "-z"]
    ).decode("utf-8")
    return sorted(name for name in output.split("\0") if name)


def is_generated_or_binary(root, name):
    """Historical compiled objects, IDE build products and generated reports
    are inventoried by bytes, but not assigned a source-line target."""
    path = Path(name)
    if name.startswith(("build/", "dist/")) or path.suffix in {".o", ".exe", ".stackdump"}:
        return True
    if name in {"reporte_global.txt", "stock_out.json", "tests/sample_batch_out.csv"}:
        return True
    return b"\0" in (root / name).read_bytes()[:8192]


def counterpart_candidates(path):
    cpp = str(Path(path).with_suffix(".cpp")) if path.endswith(".c") else path
    return (cpp,), (path,)


def deviation(reference, candidate, tolerance):
    if candidate is None:
        return "MISSING"
    # Permit at least two lines of difference in very small headers.
    allowance = max(2, math.ceil(reference[1] * tolerance / 100))
    delta = candidate[1] - reference[1]
    if abs(delta) <= allowance:
        return f"WITHIN ({delta:+,})"
    return f"OUTSIDE ({delta:+,})"


def byte_deviation(reference, candidate, tolerance):
    """Classify physical byte-size drift independently from line-count drift."""
    if candidate is None:
        return "MISSING"
    allowance = max(32, math.ceil(reference[2] * tolerance / 100))
    delta = candidate[2] - reference[2]
    if abs(delta) <= allowance:
        return f"WITHIN ({delta:+,})"
    return f"OUTSIDE ({delta:+,})"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--c", type=Path, default=Path("."))
    parser.add_argument("--cpp", type=Path, required=True)
    parser.add_argument("--csharp", type=Path, required=True)
    parser.add_argument("--cpp-tolerance", type=float, default=15)
    parser.add_argument("--csharp-tolerance", type=float, default=25)
    parser.add_argument("--cpp-byte-tolerance", type=float, default=25,
                        help="maximum C++ byte-size drift as a percentage")
    parser.add_argument("--csharp-byte-tolerance", type=float, default=40,
                        help="maximum C# byte-size drift as a percentage")
    parser.add_argument("--strict", action="store_true",
                        help="fail if any mapped source is outside the chosen line tolerance")
    parser.add_argument("--require-native-exact", action="store_true",
                        help="fail if deliberately shared native modules differ")
    args = parser.parse_args()
    if not all(math.isfinite(x) and 0 <= x <= 100 for x in
               (args.cpp_tolerance, args.csharp_tolerance,
                args.cpp_byte_tolerance, args.csharp_byte_tolerance)):
        parser.error("tolerances must be finite percentages between 0 and 100")
    roots = (args.c, args.cpp, args.csharp)
    print("# Cross-language source inventory\n")
    for language, root in zip(("C", "C++", "C#"), roots):
        print(f"- {language}: `{revision(root)}`")
    print("\nPhysical line counts include comments and blank lines. Ratios do not measure feature coverage.")
    print("Mappings identify related files, not certified equivalents. A shared file can appear in several rows.")
    print("C# uses native BigInteger and collection types; an unmapped custom implementation does not prove a missing capability.")
    print("All tracked C files are inventoried. Generated/binary files have byte counts only; configuration and documentation have ordinary text targets.\n")
    print(f"Line targets: C++ ±{args.cpp_tolerance:g}%; C# ±{args.csharp_tolerance:g}%; "
          f"byte targets: C++ ±{args.cpp_byte_tolerance:g}%; "
          f"C# ±{args.csharp_byte_tolerance:g}%; minimum tolerance two lines/32 bytes.")
    print("The statuses are size diagnostics, not semantic test results. Missing and shared mappings remain visible.")
    print("Byte status distinguishes IDENTICAL contents, SAME_SIZE but different contents, and DIFFERENT_SIZE.\n")
    print("| C reference | C++ candidate | C++ size status | C# candidate | C# size status |")
    print("|---|---|---|---|---|")
    mappings = list(MODULES)
    known = {item[0] for item in mappings}
    generated = []
    for path in tracked_files(args.c):
        if path in known:
            continue
        if is_generated_or_binary(args.c, path):
            generated.append(path)
            continue
        cpp, cs = counterpart_candidates(path)
        mappings.append((path, cpp, cs))

    counts = {"C++": {}, "C#": {}}
    byte_counts = {"C++": {}, "C#": {}}
    selected = {"C++": set(), "C#": set()}
    native_source_bytes = {}
    for reference, cpp, cs in mappings:
        c = measure(args.c, (reference,))
        if c is None:
            raise SystemExit(f"Reference module disappeared: {reference}")
        cpp_measurement = measure(args.cpp, cpp)
        cs_measurement = measure(args.csharp, cs)
        for language, measurement in (("C++", cpp_measurement), ("C#", cs_measurement)):
            if measurement:
                selected[language].add(measurement[0])
        cpp_status = deviation(c, cpp_measurement, args.cpp_tolerance)
        cs_status = deviation(c, cs_measurement, args.csharp_tolerance)
        cpp_byte_status = byte_deviation(c, cpp_measurement, args.cpp_byte_tolerance)
        cs_byte_status = byte_deviation(c, cs_measurement, args.csharp_byte_tolerance)
        for language, status in (("C++", cpp_status), ("C#", cs_status)):
            key = status.split()[0]
            counts[language][key] = counts[language].get(key, 0) + 1
        for language, status in (("C++", cpp_byte_status), ("C#", cs_byte_status)):
            key = status.split()[0]
            byte_counts[language][key] = byte_counts[language].get(key, 0) + 1
        cpp_bytes = byte_relation(args.c, c, args.cpp, cpp_measurement)
        cs_bytes = byte_relation(args.c, c, args.csharp, cs_measurement)
        if Path(reference).suffix in {".c", ".h"}:
            native_source_bytes[cpp_bytes] = native_source_bytes.get(cpp_bytes, 0) + 1
        print(f"| {cell(c)} | {cell(cpp_measurement, c)} | "
              f"{cpp_status}; {cpp_byte_status}; {cpp_bytes} | "
              f"{cell(cs_measurement, c)} | "
              f"{cs_status}; {cs_byte_status}; {cs_bytes} |")

    print("\n## Size-target summary\n")
    for language, values in counts.items():
        byte_values = byte_counts[language]
        print(f"- {language}: {values.get('WITHIN', 0)} within line target, "
              f"{values.get('OUTSIDE', 0)} outside line target, "
              f"{values.get('MISSING', 0)} missing; "
              f"{byte_values.get('WITHIN', 0)} within byte target, "
              f"{byte_values.get('OUTSIDE', 0)} outside byte target, "
              f"{byte_values.get('MISSING', 0)} missing.")

    print("\n## Native source byte equivalence")
    for status in ("IDENTICAL", "SAME_SIZE", "DIFFERENT_SIZE", "MISSING"):
        print(f"- {status}: {native_source_bytes.get(status, 0)} C source/header mappings.")

    print("\n## Deliberately shared native source files")
    print("| C file | C++ byte status |")
    print("|---|---|")
    exact_checks = list(exact_native_comparison(args.c, args.cpp))
    for name, status in exact_checks:
        print(f"| `{name}` | {status} |")
    exact_count = sum(status == "IDENTICAL" for _, status in exact_checks)
    print(f"\n{exact_count}/{len(exact_checks)} deliberately shared files are byte-identical.")

    print("\n## Logical module groups (separate from individual-file targets)\n")
    print("Group membership is explicit and can overlap other groups. Do not sum group rows.")
    print("| Module | C | C++ | C# |")
    print("|---|---|---|---|")
    for title, c_names, cpp_names, cs_names in GROUPS:
        groups = [measure_group(root, names) for root, names in
                  zip(roots, (c_names, cpp_names, cs_names))]
        reference_lines = sum(item[1] for item in groups[0][0])
        print(f"| {title} | {group_cell(groups[0])} | "
              f"{group_cell(groups[1], reference_lines)} | "
              f"{group_cell(groups[2], reference_lines)} |")

    print("\n## Unique tracked-file totals (no repeated mappings)\n")
    print("| Language | Text files | Text lines | Text bytes | Generated/binary files | Generated/binary bytes |")
    print("|---|---:|---:|---:|---:|---:|")
    for language, root in zip(("C", "C++", "C#"), roots):
        source_count = source_lines = source_bytes = binary_count = binary_bytes = 0
        for path in tracked_files(root):
            if is_generated_or_binary(root, path):
                binary_count += 1
                binary_bytes += (root / path).stat().st_size
            else:
                result = measure(root, (path,))
                if result is not None:
                    source_count += 1
                    source_lines += result[1]
                    source_bytes += result[2]
        print(f"| {language} | {source_count:,} | {source_lines:,} | "
              f"{source_bytes:,} | {binary_count:,} | {binary_bytes:,} |")

    print("\n## Generated and binary files (bytes only; excluded from source targets)\n")
    print("| C reference | C bytes | C++ bytes | C# bytes |")
    print("|---|---:|---:|---:|")
    for path in generated:
        values = []
        for root in (args.c, args.cpp, args.csharp):
            file = root / path
            values.append(f"{file.stat().st_size:,}" if file.is_file() else "Missing")
        print(f"| `{path}` | " + " | ".join(values) + " |")

    print("\n## Additional modules and files in each port\n")
    for language, root, index in (("C++", args.cpp, 1), ("C#", args.csharp, 2)):
        # A fallback that was not selected still needs to appear in the report.
        known_candidates = set(selected[language])
        known_candidates.update(generated)
        print(f"### {language}")
        for path in tracked_files(root):
            if path not in known_candidates:
                file = root / path
                if is_generated_or_binary(root, path):
                    print(f"- `{path}` ({file.stat().st_size:,} bytes; generated/binary)")
                else:
                    print(f"- {cell(measure(root, (path,)))}")

    print("\n## Additional C# modules to review for cross-cutting features\n")
    for path in sorted(args.csharp.glob("ProgVorazCs.Core/*.cs")):
        name = path.relative_to(args.csharp).as_posix()
        print(f"- {cell(measure(args.csharp, (name,)))}")

    if args.require_native_exact and exact_count != len(exact_checks):
        raise SystemExit(1)
    if args.strict and any(
        values.get("OUTSIDE", 0) or values.get("MISSING", 0)
        for values in counts.values()
    ):
        raise SystemExit(1)
    if args.strict and any(
        values.get("OUTSIDE", 0) or values.get("MISSING", 0)
        for values in byte_counts.values()
    ):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
