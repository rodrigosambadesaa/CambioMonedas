#!/usr/bin/env python3
"""Deterministic exchange parity: positive, identity, reverse and absent stub rates."""
import os
import re
import subprocess
import sys

if len(sys.argv) < 2:
    raise SystemExit("usage: test_exchange_stub.py EXECUTABLE [ARG ...]")

base = sys.argv[1:]
env = {**os.environ, "PROGVORAZ_EXCHANGE_SOURCE": "stub", "PROGVORAZ_LANG": "es"}

def invoke(*args):
    return subprocess.run([*base, "--convert", *args], capture_output=True, text=True,
                          env=env, timeout=30)

for arguments, expected in [
    (("EUR", "USD", "100"), 109),
    (("USD", "EUR", "109"), 100),
    (("EUR", "EUR", "100"), 100),
]:
    result = invoke(*arguments)
    assert result.returncode == 0, (arguments, result.stdout, result.stderr)
    found = re.search(r"Destino=(\d+)", result.stdout)
    assert found and int(found.group(1)) == expected, (arguments, result.stdout, result.stderr)


# Values larger than signed 64-bit and cent values requiring exact half-up
# rounding. Python integers are the independent reference oracle.
def rounded(numerator, denominator, amount):
    return (amount * numerator * 2 + denominator) // (2 * denominator)

for source, target, amount, numerator, denominator in [
    ("EUR", "USD", 50, 109, 100),       # exact 54.5 -> 55
    ("EUR", "USD", 1, 109, 100),
    ("USD", "EUR", 50, 917, 1000),
    ("EUR", "USD", 0, 109, 100),
    ("EUR", "EUR", 10**45 + 123, 1, 1),
    ("EUR", "USD", 10**40 + 12345, 109, 100),
    ("USD", "EUR", 10**40 + 125, 917, 1000),
]:
    outcome = invoke(source, target, str(amount))
    assert outcome.returncode == 0, (source, target, amount, outcome.stdout, outcome.stderr)
    match = re.search(r"Destino=(\d+)", outcome.stdout)
    expected = rounded(numerator, denominator, amount)
    assert match is not None and int(match.group(1)) == expected, (
        source, target, amount, expected, outcome.stdout, outcome.stderr
    )

for invalid in ("-1", "+5", "1.5", "1e10", "nonnumeric", "123garbage"):
    outcome = invoke("EUR", "USD", invalid)
    assert outcome.returncode != 0, ("Malformed integer accepted", invalid, outcome.stdout)

missing_amount = subprocess.run([*base, "--convert", "EUR", "USD"],
                                capture_output=True, text=True, env=env, timeout=30)
assert missing_amount.returncode != 0, "Missing --convert amount should be rejected."

result = invoke("EUR", "JPY", "100")
assert result.returncode != 0, "An absent EUR/JPY rate must never be fabricated."
# Preserve digits beyond the precision of double or System.Decimal.
import shutil
import tempfile
from pathlib import Path
with tempfile.TemporaryDirectory(prefix="c-exact-rate-") as tmp:
    work = Path(tmp)
    for filename in ("monedas.txt", "stock.txt"):
        shutil.copy2(filename, work / filename)
    literal = "1." + "0" * 39 + "1"
    (work / "rates_stub.json").write_text('{"EUR_USD":' + literal + '}', encoding="utf-8")
    amount = 10**40
    command = [str(Path(part).resolve()) if Path(part).exists() else part for part in base]
    result = subprocess.run([*command, "--convert", "EUR", "USD", str(amount)],
                            cwd=work, env=env, capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, (result.stdout, result.stderr)
    found = re.search(r"Destino=(\d+)", result.stdout)
    assert found and int(found.group(1)) == amount + 1, (result.stdout, result.stderr)

    malformed = [
        b'{"EUR_USD":1.09} trailing',
        b'{"wrapper":{"EUR_USD":1.09}}',
        b'{"EUR_USD":1.09,"EUR_USD":2}',
        b'{"EUR_USD":1.09,"OTHER":2,"OTHER":3}',
        b'{"EUR_USD":1.09,}',
        b'{"EUR_USD":01.09}',
        b'{"EUR_USD":1.}',
        b'{"EUR_USD":"1.09"}',
        b'{"EUR_USD":0}',
        b'{"EUR_USD":-1}',
        b'{"EUR_USD":1e0}',
        b'{"EUR_USD":1.09}\x00',
        b'{"EUR_USD":1.09}' + b' ' * 16384,
    ]
    for document in malformed:
        (work / "rates_stub.json").write_bytes(document)
        result = subprocess.run([*command, "--convert", "EUR", "USD", "100"],
                                cwd=work, env=env, capture_output=True, text=True, timeout=30)
        assert result.returncode != 0, (document[:100], result.stdout, result.stderr)
    valid = b'{"EUR_USD":1.09}'
    (work / "rates_stub.json").write_bytes(valid + b' ' * (16384 - len(valid)))
    result = subprocess.run([*command, "--convert", "EUR", "USD", "100"],
                            cwd=work, env=env, capture_output=True, text=True, timeout=30)
    assert result.returncode == 0 and "Destino=109" in result.stdout, result.stdout


print("PASS: decimal stub conversions, 64-bit overflow regressions, half-up rounding and strict inputs")
