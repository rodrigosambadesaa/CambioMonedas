#!/usr/bin/env python3
"""Exercise exact arbitrary-precision currency conversion in the C portable GUI."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="c-portable-gui-conversion-") as directory:
    root = Path(directory)
    (root / "monedas.txt").write_text("euro\n1\ndolar\n1\n", encoding="utf-8")
    initial = "euro\n9\ndolar\n9\n"
    (root / "stock.txt").write_text(initial, encoding="utf-8")
    literal = "1." + "0" * 39 + "1"
    (root / "rates_stub.json").write_text('{"EUR_USD":' + literal + '}', encoding="utf-8")
    amount = 10**40
    result = subprocess.run([str(binary)], input=f"convertir\neuro\n{amount}\ndolar\nn\n\nsalir\n",
                            cwd=root, env={**os.environ, "PROGVORAZ_LANG": "es",
                            "PROGVORAZ_EXCHANGE_SOURCE": "stub"},
                            capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, (result.stdout, result.stderr)
    assert f"{amount} euro-centimos -> {amount + 1} dolar-centimos" in result.stdout, result.stdout
    assert (root / "stock.txt").read_text() == initial
    print("PASS: portable GUI conversion preserves all 40 fractional digits")
