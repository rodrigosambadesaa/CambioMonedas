#ifndef BIGINT_H
#define BIGINT_H

#include <stddef.h>
#include "vector_dinamico.h"

typedef struct
{
    char *digits;
} BigInt;

typedef struct
{
    BigInt *items;
    size_t len;
    vectorP storage;
} BigIntArray;

/* Initialize from nonempty ASCII decimal digits; normalize leading zeros.
 * Arithmetic operands must be initialized canonical nonnegative numbers.
 * Failed arithmetic operations leave initialized destinations unchanged. */
int bigint_init(BigInt *n, const char *text);
int bigint_set(BigInt *dest, const BigInt *src);
void bigint_free(BigInt *n);

int bigint_compare(const BigInt *a, const BigInt *b);
int bigint_is_zero(const BigInt *n);

int bigint_add(const BigInt *a, const BigInt *b, BigInt *out);
int bigint_subtract(const BigInt *a, const BigInt *b, BigInt *out);
int bigint_multiply(const BigInt *a, const BigInt *b, BigInt *out);
/* Quotient and remainder must be distinct initialized destinations.
 * Either may alias an input; on failure both destinations are preserved. */
int bigint_divmod(const BigInt *a, const BigInt *b, BigInt *quotient, BigInt *remainder);

/* Creates a nonempty replacement; preserves the existing array on failure. */
int bigint_array_create(BigIntArray *arr, size_t len);
int bigint_array_set(BigIntArray *arr, size_t idx, const BigInt *value);
/* Redimensiona, conserva valores existentes y deja el arreglo intacto si falla.
 * Se permite longitud cero; los elementos nuevos se inicializan a cero. */
int bigint_array_resize(BigIntArray *arr, size_t new_len);
void bigint_array_free(BigIntArray *arr);

#endif
