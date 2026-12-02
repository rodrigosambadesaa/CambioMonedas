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
    ("main.c", ("main.cpp",), ("ProgVorazCs.Console/Program.cs", "ProgVorazCs.Console/CliHost.cs")),
    ("app_console.c", ("app_console.cpp",), ("ProgVorazCs.Console/app_console.cs",)),
    ("app_console.h", ("app_console.h",), ("ProgVorazCs.Console/app_console.cs",)),
    ("algoritmo_cambio.c", ("algoritmo_cambio.cpp",), ("ProgVorazCs.Core/EnhancedChangeEngine.cs",)),
    ("algoritmo_cambio.h", ("algoritmo_cambio.h",), ("ProgVorazCs.Core/EnhancedChangeEngine.cs",)),
    ("bigint.c", ("bigint.cpp",), ()),
    ("bigint.h", ("bigint.h",), ()),
    ("batch_cli.c", ("batch_cli.cpp", "portable_cli.cpp"), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("batch_cli.h", ("batch_cli.h", "portable_cli.h"), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("server_http.c", ("server_http.cpp", "portable_cli.cpp"), ("ProgVorazCs.Core/LocalHttpServer.cs",)),
    ("server_http.h", ("server_http.h", "portable_cli.h"), ("ProgVorazCs.Core/LocalHttpServer.cs",)),
    ("moneda_gestion.c", ("moneda_gestion.cpp",), ("ProgVorazCs.Core/CurrencyRepository.cs",)),
    ("moneda_gestion.h", ("moneda_gestion.h",), ("ProgVorazCs.Core/CurrencyData.cs",)),
    ("exchange_api.c", ("exchange_api.cpp",), ("ProgVorazCs.Core/ExchangeRates.cs",)),
    ("exchange_api.h", ("exchange_api.h",), ("ProgVorazCs.Core/ExchangeRates.cs",)),
    ("csv_io.c", ("csv_io.cpp",), ("ProgVorazCs.Core/CsvIo.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("csv_io.h", ("csv_io.h",), ("ProgVorazCs.Core/CsvIo.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("json_io.c", ("json_io.cpp",), ("ProgVorazCs.Core/PortableServices.cs",)),
    ("json_io.h", ("json_io.h",), ("ProgVorazCs.Core/PortableServices.cs",)),
    ("gui_launcher.c", ("gui_launcher.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_launcher.h", ("gui_launcher.h",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_portable.c", ("gui_portable.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_window.c", ("gui_window.cpp",), ("ProgVorazCs.Gui/Form1.cs",)),
    ("vector_dinamico.c", ("vector_dinamico.cpp",), ()),
    ("vector_dinamico.h", ("vector_dinamico.h",), ()),
    ("logger.c", ("logger.cpp",), ("ProgVorazCs.Core/DiagnosticLogger.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("logger.h", ("logger.h",), ("ProgVorazCs.Core/DiagnosticLogger.cs", "ProgVorazCs.Core/BatchCli.cs")),
    ("progvoraz_locale.c", ("progvoraz_locale.cpp",), ("ProgVorazCs.Core/ProgVorazLocale.cs", "ProgVorazCs.Core/TextKey.cs")),
    ("progvoraz_locale.h", ("progvoraz_locale.h",), ("ProgVorazCs.Core/ProgVorazLocale.cs", "ProgVorazCs.Core/TextKey.cs")),
]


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


def tracked_sources(root):
    """Include every tracked native source/header and shared test script."""
    output = subprocess.check_output(
        ["git", "-C", str(root), "ls-files", "-z"]
    ).decode("utf-8")
    return sorted(
        name for name in output.split("\0")
        if name and (
            Path(name).suffix in {".c", ".h", ".swift"}
            or name.startswith("tests/") and Path(name).suffix in {".py", ".sh"}
            or name.startswith("scripts/") and Path(name).suffix == ".sh"
        )
    )


def deviation(reference, candidate, tolerance):
    if candidate is None:
        return "MISSING"
    # Permit at least two lines of difference in very small headers.
    allowance = max(2, math.ceil(reference[1] * tolerance / 100))
    delta = candidate[1] - reference[1]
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
    parser.add_argument("--strict", action="store_true",
                        help="fail if any mapped source is outside the chosen line tolerance")
    args = parser.parse_args()
    if not all(math.isfinite(x) and 0 <= x <= 100 for x in
               (args.cpp_tolerance, args.csharp_tolerance)):
        parser.error("tolerances must be finite percentages between 0 and 100")
    roots = (args.c, args.cpp, args.csharp)
    print("# Cross-language source inventory\n")
    for language, root in zip(("C", "C++", "C#"), roots):
        print(f"- {language}: `{revision(root)}`")
    print("\nPhysical line counts include comments and blank lines. Ratios do not measure feature coverage.")
    print("Mappings identify related files, not certified equivalents. A shared file can appear in several rows.")
    print("C# uses native BigInteger and collection types; an unmapped custom implementation does not prove a missing capability.\n")
    print(f"Line targets: C++ ±{args.cpp_tolerance:g}%; C# ±{args.csharp_tolerance:g}%; minimum tolerance two lines.")
    print("The statuses are size diagnostics, not semantic test results. Missing and shared mappings remain visible.\n")
    print("| C reference | C++ candidate | C++ size status | C# candidate | C# size status |")
    print("|---|---|---|---|---|")
    mappings = list(MODULES)
    known = {item[0] for item in mappings}
    for path in tracked_sources(args.c):
        if path in known:
            continue
        cpp_path = str(Path(path).with_suffix(".cpp")) if path.endswith(".c") else path
        mappings.append((path, (cpp_path,), (path,)))

    counts = {"C++": {}, "C#": {}}
    for reference, cpp, cs in mappings:
        c = measure(args.c, (reference,))
        if c is None:
            raise SystemExit(f"Reference module disappeared: {reference}")
        cpp_measurement = measure(args.cpp, cpp)
        cs_measurement = measure(args.csharp, cs)
        cpp_status = deviation(c, cpp_measurement, args.cpp_tolerance)
        cs_status = deviation(c, cs_measurement, args.csharp_tolerance)
        for language, status in (("C++", cpp_status), ("C#", cs_status)):
            key = status.split()[0]
            counts[language][key] = counts[language].get(key, 0) + 1
        print(f"| {cell(c)} | {cell(cpp_measurement, c)} | {cpp_status} | "
              f"{cell(cs_measurement, c)} | {cs_status} |")

    print("\n## Size-target summary\n")
    for language, values in counts.items():
        print(f"- {language}: {values.get('WITHIN', 0)} within target, "
              f"{values.get('OUTSIDE', 0)} outside target, {values.get('MISSING', 0)} missing.")

    print("\n## Additional C# modules to review for cross-cutting features\n")
    for path in sorted(args.csharp.glob("ProgVorazCs.Core/*.cs")):
        name = path.relative_to(args.csharp).as_posix()
        print(f"- {cell(measure(args.csharp, (name,)))}")

    if args.strict and any(
        values.get("OUTSIDE", 0) or values.get("MISSING", 0)
        for values in counts.values()
    ):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
