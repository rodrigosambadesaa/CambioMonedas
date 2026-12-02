#!/usr/bin/env python3
"""Report source-file correspondence and physical line counts across all ports.

Ratios are diagnostics, not proof of missing functionality. Shared modules and
language-native equivalents are explicitly identified; missing files are visible.
No source files are modified and the script uses only the Python standard library.
"""
import argparse
from pathlib import Path
import subprocess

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
    ("csv_io.c", ("csv_io.cpp",), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("csv_io.h", ("csv_io.h",), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("json_io.c", ("json_io.cpp",), ("ProgVorazCs.Core/PortableServices.cs",)),
    ("json_io.h", ("json_io.h",), ("ProgVorazCs.Core/PortableServices.cs",)),
    ("gui_launcher.c", ("gui_launcher.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_launcher.h", ("gui_launcher.h",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_portable.c", ("gui_portable.cpp",), ("ProgVorazCs.Console/gui_portable.cs",)),
    ("gui_window.c", ("gui_window.cpp",), ("ProgVorazCs.Gui/Form1.cs",)),
    ("vector_dinamico.c", ("vector_dinamico.cpp",), ()),
    ("vector_dinamico.h", ("vector_dinamico.h",), ()),
    ("logger.c", ("logger.cpp",), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("logger.h", ("logger.h",), ("ProgVorazCs.Core/BatchCli.cs", "ProgVorazCs.Core/PortableServices.cs")),
    ("progvoraz_locale.c", ("progvoraz_locale.cpp",), ("ProgVorazCs.Core/TextKey.cs",)),
    ("progvoraz_locale.h", ("progvoraz_locale.h",), ("ProgVorazCs.Core/TextKey.cs",)),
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
    suffix = f"; {lines / reference * 100:.0f}% lines" if reference else ""
    return f"`{name}` ({lines:,} lines; {size:,} bytes{suffix})"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--c", type=Path, default=Path("."))
    parser.add_argument("--cpp", type=Path, required=True)
    parser.add_argument("--csharp", type=Path, required=True)
    args = parser.parse_args()
    roots = (args.c, args.cpp, args.csharp)
    print("# Cross-language source inventory\n")
    for language, root in zip(("C", "C++", "C#"), roots):
        print(f"- {language}: `{revision(root)}`")
    print("\nPhysical line counts include comments and blank lines. Ratios do not measure feature coverage.")
    print("Mappings identify related files, not certified equivalents. A shared file can appear in several rows.")
    print("C# uses native BigInteger and collection types; an unmapped custom implementation does not prove a missing capability.\n")
    print("| C reference | C++ candidate | C# candidate |")
    print("|---|---|---|")
    for reference, cpp, cs in MODULES:
        c = measure(args.c, (reference,))
        if c is None:
            raise SystemExit(f"Reference module disappeared: {reference}")
        print(f"| {cell(c)} | {cell(measure(args.cpp, cpp), c[1])} | {cell(measure(args.csharp, cs), c[1])} |")

    print("\n## Additional C# modules to review for cross-cutting features\n")
    for path in sorted(args.csharp.glob("ProgVorazCs.Core/*.cs")):
        name = path.relative_to(args.csharp).as_posix()
        print(f"- {cell(measure(args.csharp, (name,)))}")


if __name__ == "__main__":
    main()
