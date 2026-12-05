# BigInt division benchmark

Run from the repository root with a C11 compiler:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -I. tests/benchmark_bigint_division.c bigint.c vector_dinamico.c -o benchmark_bigint_division
./benchmark_bigint_division
```

The CSV output reports mean CPU seconds per division, including validation of
the quotient and remainder and replacement of the previous outputs.
Inputs are constructed independently of the BigInt implementation.
The warm-up operation is excluded from timing. It covers a 10,000-digit
dividend with a one-digit divisor and general division with 128-, 512- and
2,048-digit divisors, using maximal quotient digits and remainder.

Compare runs on the same machine, compiler version and optimization flags.
Timing is informational, not a pass/fail performance threshold; an incorrect
result or allocation failure returns a nonzero exit status.

For exhaustive correctness coverage, run the existing Python property oracle.
