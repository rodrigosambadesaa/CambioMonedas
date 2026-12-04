#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "bigint.h"

/* *duplicar: Funcion auxiliar. Ejecuta su logica, valida parametros de entrada y retorna un estado. */
/* funcion duplicar: contiene la logica principal de esta operacion. */
static char *duplicar(const char *s)
{
    size_t len;
    char *copia;

    /* if: comprueba s == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es evitar que se intente duplicar un puntero nulo, lo cual podría causar un comportamiento indefinido o un fallo en tiempo de ejecución.
    // Al retornar NULL en este caso, se indica que no se pudo realizar la duplicación debido a un argumento inválido.
    // Explicación lógica detallada del funcionamiento: Si el puntero 's' es nulo, significa que no hay una cadena válida para duplicar. Por lo tanto, la función retorna NULL para indicar que no se puede crear una copia de una cadena inexistente.
    if (s == NULL)
        return NULL;

    len = strlen(s) + 1;
    copia = (char *)malloc(len);
    /* if: comprueba copia == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si la asignación de memoria para la copia de la cadena fue exitosa. Si malloc devuelve NULL, significa que no se pudo asignar memoria suficiente, lo cual podría ocurrir por falta de recursos del sistema.
    // Al retornar NULL en este caso, se indica que la duplicación de la cadena no pudo completarse debido a un error de asignación de memoria.
    // Explicación lógica detallada del funcionamiento: La función malloc intenta reservar un bloque de memoria del tamaño especificado (len). Si la reserva falla, malloc devuelve NULL. Por lo tanto, se verifica si 'copia' es NULL para manejar adecuadamente el error y evitar desreferenciar un puntero nulo más adelante en el código.
    if (copia == NULL)
        return NULL;

    // La siguiente instrucción copia el contenido de la cadena original 's' a la nueva ubicación de memoria 'copia', incluyendo el carácter nulo de terminación.
    memcpy(copia, s, len);
    return copia;
}

/* texto_valido_entero_no_negativo: Funcion auxiliar. Ejecuta su logica, valida parametros de entrada y retorna un estado. */
/* funcion texto_valido_entero_no_negativo: contiene la logica principal de esta operacion. */
static int texto_valido_entero_no_negativo(const char *text)
{
    size_t i;

    /* if: comprueba text == NULL || *text == '\0' antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si el puntero 'text' es nulo o si apunta a una cadena vacía. En ambos casos, no se puede considerar que el texto represente un entero no negativo válido.
    // Al retornar 0 en este caso, se indica que el texto no es válido como entero no negativo.
    if (text == NULL || *text == '\0')
        return 0;

    /* for: itera segun i = 0; text[i] != '\0'; i++ para recorrer el bloque. */
    // El objetivo de este bucle for es recorrer cada carácter de la cadena 'text' hasta llegar al carácter nulo de terminación. Se utiliza para verificar que todos los caracteres sean dígitos numéricos.
    for (i = 0; text[i] != '\0'; i++)
    {
        /* if: comprueba !isdigit((unsigned char)text[i]) antes de ejecutar esta rama. */
        // El objetivo de este if es verificar si el carácter actual no es un dígito numérico. La función isdigit() devuelve un valor distinto de cero si el carácter es un dígito, y cero en caso contrario.
        // Se utiliza (unsigned char) para evitar problemas con caracteres con signo en sistemas donde char es signed por defecto. Si se encuentra un carácter que no es un dígito, se retorna 0, indicando que el texto no es un entero no negativo válido.
        if (text[i] < '0' || text[i] > '9')
            return 0;
    }

    return 1;
}

/* Arithmetic accepts only canonical, initialized decimal representations.
 * A public struct can otherwise carry an empty string, a non-digit or
 * a noncanonical zero that breaks the long-division invariant.
 */
static int bigint_valido(const BigInt *n)
{
    return n && texto_valido_entero_no_negativo(n->digits) &&
        (n->digits[0] != '0' || n->digits[1] == '\0');
}

/* *normalizar: Funcion auxiliar. Ejecuta su logica, valida parametros de entrada y retorna un estado. */
/* funcion normalizar: contiene la logica principal de esta operacion. */
static char *normalizar(const char *text)
{
    size_t i = 0;

    /* if: comprueba text == NULL || *text == '\0' antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si el puntero 'text' es nulo o si apunta a una cadena vacía. En ambos casos, no se puede considerar que el texto represente un entero no negativo válido.
    // Al retornar NULL en este caso, se indica que la normalización no se puede realizar debido a un texto inválido.
    if (text == NULL || *text == '\0')
        return NULL;

    /* while: repite el bloque mientras se cumpla text[i] == '0' && text[i + 1] != '\0'. */
    // El objetivo de este bucle while es avanzar el índice 'i' mientras se encuentren ceros a la izquierda en la cadena 'text', pero asegurándose de no eliminar el último cero si toda la cadena es "0".
    // Explicación lógica detallada del funcionamiento: El bucle continúa incrementando 'i' mientras el carácter actual sea '0' y el siguiente carácter no sea el final de la cadena. Esto permite eliminar los ceros a la izquierda, dejando al menos un dígito en la cadena resultante.
    while (text[i] == '0' && text[i + 1] != '\0')
        i++;

    return duplicar(text + i);
}

/* bigint_init: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_init: contiene la logica principal de esta operacion. */
int bigint_init(BigInt *n, const char *text)
{
    char *normalizado;

    /* if: comprueba n == NULL || !texto_valido_entero_no_negativo(text) antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si el puntero 'n' es nulo o si el texto no representa un entero no negativo válido. En ambos casos, no se puede inicializar el BigInt.
    // Al retornar 0 en este caso, se indica que la inicialización no se pudo realizar debido a parámetros inválidos.
    // Explicación lógica detallada del funcionamiento: Si 'n' es NULL, significa que no hay una estructura BigInt válida para inicializar. Si el texto no es un entero no negativo válido, no se puede representar correctamente en la estructura BigInt. Por lo tanto, se retorna 0 para indicar el fallo en la inicialización.
    if (n == NULL || !texto_valido_entero_no_negativo(text))
        return 0;

    normalizado = normalizar(text);
    /* if: comprueba normalizado == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si la normalización del texto falló, lo que podría ocurrir si hubo un error de memoria al duplicar la cadena. En este caso, no se puede inicializar el BigInt correctamente.
    // Al retornar 0 en este caso, se indica que la inicialización no se pudo realizar debido a un error en la normalización del texto.
    // Explicación lógica detallada del funcionamiento: Si la función normalizar devuelve NULL, significa que no se pudo crear una copia válida del texto normalizado, posiblemente debido a un fallo de memoria. Por lo tanto, se retorna 0 para indicar que la inicialización del BigInt no se pudo completar correctamente.
    if (normalizado == NULL)
        return 0;

    // La siguiente instrucción asigna la cadena normalizada al campo 'digits' de la estructura BigInt, completando así la inicialización del número grande.
    // Explicación lógica detallada del funcionamiento: Se asigna la cadena normalizada a 'n->digits', lo que permite que la estructura BigInt represente correctamente el número grande sin ceros a la izquierda. La función retorna 1 para indicar que la inicialización fue exitosa.
    /* Reinitializing a live BigInt must release the previous owned buffer.
       Duplicate first so bigint_init(&n, n.digits) also remains valid. */
    free(n->digits);
    n->digits = normalizado;
    return 1;
}

/* bigint_set: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_set: contiene la logica principal de esta operacion. */
int bigint_set(BigInt *dest, const BigInt *src)
{
    char *copia;

    /* if: comprueba dest == NULL || src == NULL || src->digits == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si los punteros 'dest' o 'src' son nulos, o si 'src->digits' es nulo. En cualquiera de estos casos, no se puede realizar la operación de copia.
    // Al retornar 0 en este caso, se indica que la operación de copia no se pudo realizar debido a parámetros inválidos.
    // Explicación lógica detallada del funcionamiento: Si 'dest' es NULL, significa que no hay una estructura BigInt válida para recibir la copia. Si 'src' es NULL o 'src->digits' es NULL, significa que no hay un número grande válido para copiar. Por lo tanto, se retorna 0 para indicar que la operación de copia no se pudo completar correctamente.
    if (dest == NULL || !bigint_valido(src))
        return 0;

    copia = duplicar(src->digits);
    /* if: comprueba copia == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si la duplicación de la cadena 'src->digits' falló, lo que podría ocurrir si hubo un error de memoria al duplicar la cadena. En este caso, no se puede realizar la operación de copia correctamente.
    // Al retornar 0 en este caso, se indica que la operación de copia no se pudo realizar debido a un error en la duplicación de la cadena.
    // Explicación lógica detallada del funcionamiento: Si la función duplicar devuelve NULL, significa que no se pudo crear una copia válida de la cadena 'src->digits', posiblemente debido a un fallo de memoria. Por lo tanto, se retorna 0 para indicar que la operación de copia no se pudo completar correctamente.
    if (copia == NULL)
        return 0;

    free(dest->digits);
    dest->digits = copia;
    return 1;
}

/* bigint_free: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_free: contiene la logica principal de esta operacion. */
void bigint_free(BigInt *n)
{
    /* if: comprueba n == NULL antes de ejecutar esta rama. */
    // El objetivo de este if es verificar si el puntero 'n' es nulo. Si es nulo, no hay una estructura BigInt válida para liberar, y por lo tanto, no se debe intentar acceder a ella.
    // Al retornar en este caso, se evita un posible fallo en tiempo de ejecución al intentar liberar memoria de un puntero nulo.
    // Explicación lógica detallada del funcionamiento: Si 'n' es NULL, significa que no hay una estructura BigInt válida para liberar. Intentar acceder a un puntero nulo podría causar un comportamiento indefinido o un fallo en tiempo de ejecución. Por lo tanto, se retorna inmediatamente para evitar cualquier operación sobre un puntero nulo.
    if (n == NULL)
        return;

    free(n->digits);
    n->digits = NULL;
}

/* bigint_compare: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_compare: contiene la logica principal de esta operacion. */
int bigint_compare(const BigInt *a, const BigInt *b)
{
    size_t la;
    size_t lb;
    int cmp;

    /* if: comprueba a == NULL || b == NULL || a->digits == NULL || b->digits == NULL antes de ejecutar esta rama. */
    if (a == NULL || b == NULL || a->digits == NULL || b->digits == NULL)
        return 0;

    la = strlen(a->digits);
    lb = strlen(b->digits);

    /* if: comprueba la < lb antes de ejecutar esta rama. */
    if (la < lb)
        return -1;
    /* if: comprueba la > lb antes de ejecutar esta rama. */
    if (la > lb)
        return 1;

    cmp = strcmp(a->digits, b->digits);
    /* if: comprueba cmp < 0 antes de ejecutar esta rama. */
    if (cmp < 0)
        return -1;
    /* if: comprueba cmp > 0 antes de ejecutar esta rama. */
    if (cmp > 0)
        return 1;
    return 0;
}

/* bigint_is_zero: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_is_zero: contiene la logica principal de esta operacion. */
int bigint_is_zero(const BigInt *n)
{
    return n != NULL && n->digits != NULL && strcmp(n->digits, "0") == 0;
}

/* bigint_add: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_add: contiene la logica principal de esta operacion. */
int bigint_add(const BigInt *a, const BigInt *b, BigInt *out)
{
    size_t la;
    size_t lb;
    size_t maxlen;
    char *tmp;
    int carry = 0;

    /* if: comprueba a == NULL || b == NULL || out == NULL || a->digits == NULL || b->digi... antes de ejecutar esta rama. */
    if (out == NULL || !bigint_valido(a) || !bigint_valido(b))
        return 0;

    la = strlen(a->digits);
    lb = strlen(b->digits);
    maxlen = la > lb ? la : lb;

    if (maxlen > SIZE_MAX - 2)
        return 0;
    tmp = (char *)malloc(maxlen + 2);
    /* if: comprueba tmp == NULL antes de ejecutar esta rama. */
    if (tmp == NULL)
        return 0;

    tmp[maxlen + 1] = '\0';

    /* for: itera segun size_t k = 0; k < maxlen; k++ para recorrer el bloque. */
    for (size_t k = 0; k < maxlen; k++)
    {
        int da = (la > k) ? (a->digits[la - 1 - k] - '0') : 0;
        int db = (lb > k) ? (b->digits[lb - 1 - k] - '0') : 0;
        int s = da + db + carry;
        tmp[maxlen - k] = (char)('0' + (s % 10));
        carry = s / 10;
    }

    tmp[0] = (char)('0' + carry);

    {
        BigInt res = {0};
        char *norm = carry ? duplicar(tmp) : duplicar(tmp + 1);
        free(tmp);
        /* if: comprueba norm == NULL antes de ejecutar esta rama. */
        if (norm == NULL)
            return 0;
        res.digits = norm;
        bigint_free(out);
        *out = res;
    }

    return 1;
}

/* bigint_subtract: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_subtract: contiene la logica principal de esta operacion. */
int bigint_subtract(const BigInt *a, const BigInt *b, BigInt *out)
{
    size_t la;
    size_t lb;
    char *tmp;
    int borrow = 0;

    /* if: comprueba a == NULL || b == NULL || out == NULL || a->digits == NULL || b->digi... antes de ejecutar esta rama. */
    if (out == NULL || !bigint_valido(a) || !bigint_valido(b))
        return 0;

    /* if: comprueba bigint_compare(a, b) < 0 antes de ejecutar esta rama. */
    if (bigint_compare(a, b) < 0)
        return 0;

    la = strlen(a->digits);
    lb = strlen(b->digits);

    tmp = (char *)malloc(la + 1);
    /* if: comprueba tmp == NULL antes de ejecutar esta rama. */
    if (tmp == NULL)
        return 0;

    tmp[la] = '\0';

    /* for: itera segun size_t k = 0; k < la; k++ para recorrer el bloque. */
    for (size_t k = 0; k < la; k++)
    {
        int da = a->digits[la - 1 - k] - '0';
        int db = (lb > k) ? (b->digits[lb - 1 - k] - '0') : 0;
        int d = da - db - borrow;

        /* if: comprueba d < 0 antes de ejecutar esta rama. */
        if (d < 0)
        {
            d += 10;
            borrow = 1;
        }
        else
        {
            borrow = 0;
        }

        tmp[la - 1 - k] = (char)('0' + d);
    }

    {
        BigInt res = {0};
        char *norm = normalizar(tmp);
        free(tmp);
        /* if: comprueba norm == NULL antes de ejecutar esta rama. */
        if (norm == NULL)
            return 0;
        res.digits = norm;
        bigint_free(out);
        *out = res;
    }

    return 1;
}

/* bigint_multiply: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_multiply: contiene la logica principal de esta operacion. */
int bigint_multiply(const BigInt *a, const BigInt *b, BigInt *out)
{
    size_t la;
    size_t lb;
    int *acc;
    size_t n;
    char *tmp;

    /* if: comprueba a == NULL || b == NULL || out == NULL || a->digits == NULL || b->digi... antes de ejecutar esta rama. */
    if (out == NULL || !bigint_valido(a) || !bigint_valido(b))
        return 0;

    /* if: comprueba bigint_is_zero(a) || bigint_is_zero(b) antes de ejecutar esta rama. */
    if (bigint_is_zero(a) || bigint_is_zero(b))
    {
        /* Do not leak a previously owned destination when the product is zero.
           Prepare the replacement first to leave out unchanged on OOM. */
        BigInt zero = {0};
        if (!bigint_init(&zero, "0"))
            return 0;
        bigint_free(out);
        *out = zero;
        return 1;
    }

    la = strlen(a->digits);
    lb = strlen(b->digits);

    /* A product of la and lb decimal digits needs at most la + lb digits.
       Check both the terminator and the accumulator allocation before doing
       any addition or multiplication in size_t. On failure, out stays intact. */
    if (la > SIZE_MAX - lb || la + lb == SIZE_MAX)
        return 0;
    n = la + lb;
    if (n > SIZE_MAX / sizeof(*acc))
        return 0;

    acc = (int *)calloc(n, sizeof(*acc));
    if (acc == NULL)
        return 0;

    /* Schoolbook multiplication with immediate carry propagation.
       Each accumulator cell is always in [0,9]. Each inner iteration
       sums a digit product (<=81), a stored digit (<=9) and carry (<=9).
       Thus the maximum intermediate value is 99 regardless of input length.
       The earlier delayed-carry algorithm could overflow int for huge inputs.
       Iterate least significant digits first, preserving the decimal layout. */
    for (size_t i = la; i > 0; --i)
    {
        int da = a->digits[i - 1] - '0';
        int carry = 0;
        for (size_t k = lb; k > 0; --k)
        {
            size_t index = i + k - 1;
            int db = b->digits[k - 1] - '0';
            int current = acc[index] + da * db + carry;
            acc[index] = current % 10;
            carry = current / 10;
        }

        /* Earlier rows never write to i-1, so this cell is still zero.
           The next row consumes it during its own inner loop. */
        acc[i - 1] = carry;
    }

    tmp = (char *)malloc(n + 1);

    /* if: comprueba tmp == NULL antes de ejecutar esta rama. */
    if (tmp == NULL)
    {
        free(acc);
        return 0;
    }

    /* for: itera segun size_t k = 0; k < n; k++ para recorrer el bloque. */
    for (size_t k = 0; k < n; k++)
        tmp[k] = (char)('0' + acc[k]);
    tmp[n] = '\0';

    free(acc);

    {
        BigInt res = {0};
        char *norm = normalizar(tmp);
        free(tmp);
        /* if: comprueba norm == NULL antes de ejecutar esta rama. */
        if (norm == NULL)
            return 0;
        res.digits = norm;
        bigint_free(out);
        *out = res;
    }

    return 1;
}

/* Fast path for a positive divisor fitting in 32 bits. Parsing is exact
 * and stops at overflow, leaving the general arbitrary-precision path
 * available. Valid canonical operands are checked by the public entry.
 */
static int divisor_uint32(const BigInt *divisor, uint32_t *value)
{
    uint32_t parsed = 0;
    for (const char *p = divisor->digits; *p; ++p)
    {
        uint32_t digit = (uint32_t)(*p - '0');
        if (parsed > (UINT32_MAX - digit) / 10u)
            return 0;
        parsed = parsed * 10u + digit;
    }
    *value = parsed;
    return parsed != 0;
}

/* Decimal long division with a bounded machine-word remainder. The invariant
 * 0 <= rest < divisor ensures rest*10+digit fits in uint64_t, even for
 * UINT32_MAX. Each quotient digit is in [0,9]. There are no per-digit
 * allocations, and the original operands stay alive until both outputs
 * have been prepared, including when quotient/remainder alias the inputs.
 */
static int dividir_uint32(const BigInt *dividend, uint32_t divisor,
                          BigInt *quotient, BigInt *remainder)
{
    size_t length = strlen(dividend->digits);
    if (length == SIZE_MAX)
        return 0;

    char *digits = (char *)malloc(length + 1);
    if (!digits)
        return 0;

    uint64_t rest = 0;
    for (size_t i = 0; i < length; ++i)
    {
        uint64_t current = rest * 10u +
                           (uint64_t)(dividend->digits[i] - '0');
        digits[i] = (char)('0' + current / divisor);
        rest = current % divisor;
    }
    digits[length] = '\0';

    /* Remove leading zeros in place; preserve one digit for zero. */
    size_t first = 0;
    while (first + 1 < length && digits[first] == '0')
        ++first;
    if (first)
        memmove(digits, digits + first, length - first + 1);

    /* A uint32 remainder needs at most ten decimal digits plus NUL. */
    char remainder_text[11];
    size_t offset = sizeof(remainder_text) - 1;
    remainder_text[offset] = '\0';
    do
    {
        remainder_text[--offset] = (char)('0' + rest % 10u);
        rest /= 10u;
    } while (rest);

    BigInt staged_remainder = {0};
    if (!bigint_init(&staged_remainder, remainder_text + offset))
    {
        free(digits);
        return 0;
    }

    bigint_free(quotient);
    bigint_free(remainder);
    quotient->digits = digits;
    *remainder = staged_remainder;
    return 1;
}

/* Compare normalized decimal buffers with their known lengths. The long
 * division loop already guarantees canonical digits, so repeatedly calling
 * the public validating API would only rescan the same memory.
 */
static int comparar_digitos(const char *left, size_t left_len,
                            const char *right, size_t right_len)
{
    if (left_len != right_len)
        return left_len < right_len ? -1 : 1;
    return memcmp(left, right, left_len);
}

/* Strip redundant leading zeros without allocating. The supplied length
 * includes digits only; the terminator is copied as part of the move.
 */
static size_t normalizar_en_buffer(char *digits, size_t length)
{
    size_t first = 0;
    while (first + 1 < length && digits[first] == '0')
        ++first;
    if (first)
        memmove(digits, digits + first, length - first + 1);
    return length - first;
}

/* Subtract divisor from the mutable remainder in place. The caller has
 * proved remainder >= divisor; no unsigned index can underflow, and a
 * final borrow is impossible for canonical decimal operands.
 */
static size_t restar_en_buffer(char *rest, size_t rest_len,
                               const char *divisor, size_t divisor_len)
{
    size_t i = rest_len;
    size_t j = divisor_len;
    int borrow = 0;
    while (i > 0)
    {
        --i;
        int right = j ? divisor[--j] - '0' : 0;
        int digit = rest[i] - '0' - right - borrow;
        borrow = digit < 0;
        if (borrow)
            digit += 10;
        rest[i] = (char)('0' + digit);
    }
    return normalizar_en_buffer(rest, rest_len);
}

/* General decimal long division with reusable storage.
 *
 * Invariant: before consuming each input digit, 0 <= remainder < divisor.
 * Appending the next digit computes remainder*10 + digit exactly, requiring
 * at most one more digit than the divisor. At most nine subtractions are
 * needed to restore the invariant and determine the next quotient digit.
 *
 * Both buffers are allocated before entering the loop. There are no
 * per-digit allocations, temporary BigInts or repeated multiplications.
 * Auxiliary storage is O(dividend digits + min(dividend digits, divisor
 * digits)); the remainder buffer never grows with the quotient.
 *
 * The caller's operands and destinations stay intact until the complete
 * quotient and remainder have been obtained. This permits either output
 * to alias an input, as long as quotient and remainder are distinct.
 */
static int dividir_decimal(const BigInt *a, const BigInt *b,
                           BigInt *quotient, BigInt *remainder)
{
    const size_t la = strlen(a->digits);
    const size_t lb = strlen(b->digits);
    const size_t shorter = la < lb ? la : lb;
    if (la == SIZE_MAX || shorter > SIZE_MAX - 2)
        return 0;

    char *qdigits = (char *)malloc(la + 1);
    if (!qdigits)
        return 0;

    /* Capacity includes one possible extra digit and the NUL terminator. */
    const size_t capacity = shorter + 2;
    char *rest = (char *)malloc(capacity);
    if (!rest)
    {
        free(qdigits);
        return 0;
    }

    size_t rest_len = 1;
    rest[0] = '0';
    rest[1] = '\0';

    for (size_t i = 0; i < la; ++i)
    {
        if (rest_len == 1 && rest[0] == '0')
        {
            rest[0] = a->digits[i];
        }
        else
        {
            /* The invariant guarantees room; keep the defensive check
             * so an internal regression cannot write outside the buffer. */
            if (rest_len >= capacity - 1)
                goto fail;
            rest[rest_len++] = a->digits[i];
            rest[rest_len] = '\0';
        }

        unsigned qdigit = 0;
        while (comparar_digitos(rest, rest_len, b->digits, lb) >= 0)
        {
            if (qdigit == 9)
                goto fail; /* A tenth subtraction violates the invariant. */
            rest_len = restar_en_buffer(rest, rest_len, b->digits, lb);
            ++qdigit;
        }
        qdigits[i] = (char)('0' + qdigit);
    }

    qdigits[la] = '\0';
    normalizar_en_buffer(qdigits, la);

    /* No further fallible operations after the commit point. */
    bigint_free(quotient);
    bigint_free(remainder);
    quotient->digits = qdigits;
    remainder->digits = rest;
    return 1;

fail:
    free(qdigits);
    free(rest);
    return 0;
}

/* Divide canonical, nonnegative operands without narrowing their value.
 * The word path is linear; all other divisors use the reusable buffers.
 */
int bigint_divmod(const BigInt *a, const BigInt *b, BigInt *quotient, BigInt *remainder)
{
    if (!quotient || !remainder || quotient == remainder ||
        !bigint_valido(a) || !bigint_valido(b) || bigint_is_zero(b))
        return 0;

    uint32_t small_divisor;
    if (divisor_uint32(b, &small_divisor))
        return dividir_uint32(a, small_divisor, quotient, remainder);

    return dividir_decimal(a, b, quotient, remainder);
}

/* bigint_array_create: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_array_create: contiene la logica principal de esta operacion. */
int bigint_array_create(BigIntArray *arr, size_t len)
{
    BigIntArray staged = {0};

    if (!arr || len == 0 || len > (size_t)ULONG_MAX ||
        len > SIZE_MAX / sizeof(BigInt))
        return 0;

    /* Construct the complete replacement before releasing the caller's
       existing array. Allocation failure must not destroy valid results. */
    crear_bytes(&staged.storage, (unsigned long)len, sizeof(BigInt));
    if (!staged.storage)
        return 0;

    staged.items = (BigInt *)datos(staged.storage);
    if (!staged.items)
    {
        liberar(&staged.storage);
        return 0;
    }
    staged.len = (size_t)tamano(&staged.storage);

    /* calloc initializes every digits pointer to NULL, so cleanup remains
       safe even when initialization stops in the middle of the array. */
    for (size_t i = 0; i < staged.len; ++i)
    {
        if (!bigint_init(&staged.items[i], "0"))
        {
            bigint_array_free(&staged);
            return 0;
        }
    }

    bigint_array_free(arr);
    *arr = staged;
    return 1;
}

/* bigint_array_set: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_array_set: contiene la logica principal de esta operacion. */
int bigint_array_set(BigIntArray *arr, size_t idx, const BigInt *value)
{
    /* if: comprueba arr == NULL || value == NULL || idx >= arr->len antes de ejecutar esta rama. */
    if (arr == NULL || value == NULL || idx >= arr->len)
        return 0;

    return bigint_set(&arr->items[idx], value);
}

/* bigint_array_free: Funcion de precision arbitraria para operar con numeros grandes. */
/* funcion bigint_array_free: contiene la logica principal de esta operacion. */

/* Existing numbers keep their owned digit buffers on successful resize.
 * Failed growth must preserve length, storage and all previous values.
 */
int bigint_array_resize(BigIntArray *arr, size_t new_len)
{
    if (!arr || new_len > (size_t)ULONG_MAX ||
        new_len > SIZE_MAX / sizeof(BigInt))
        return 0;

    /* A zero-initialized array is a valid empty destination, like C++. */
    if (!arr->storage)
    {
        if (arr->items || arr->len != 0)
            return 0;
        return new_len == 0 || bigint_array_create(arr, new_len);
    }

    const size_t previous = arr->len;
    if (new_len == previous)
        return 1;

    if (new_len < previous)
    {
        /* The vector's shrink path never allocates: it clears discarded
           slots and retains capacity. Release their owned strings first. */
        for (size_t i = new_len; i < previous; ++i)
            bigint_free(&arr->items[i]);
        if (!redimensionar_bytes(arr->storage, (unsigned long)new_len))
            return 0;
        arr->items = (BigInt *)datos(arr->storage);
        arr->len = new_len;
        return 1;
    }

    /* Allocate and initialize the new numbers before moving the vector.
       This preserves the old vector even if a single zero allocation fails,
       while retaining the geometric growth strategy of vector_dinamico. */
    const size_t added = new_len - previous;
    BigInt *tail = calloc(added, sizeof(*tail));
    if (!tail)
        return 0;

    size_t initialized = 0;
    while (initialized < added)
    {
        if (!bigint_init(&tail[initialized], "0"))
            break;
        ++initialized;
    }

    if (initialized != added ||
        !redimensionar_bytes(arr->storage, (unsigned long)new_len))
    {
        for (size_t i = 0; i < initialized; ++i)
            bigint_free(&tail[i]);
        free(tail);
        return 0;
    }

    arr->items = (BigInt *)datos(arr->storage);
    for (size_t i = 0; i < added; ++i)
        arr->items[previous + i] = tail[i];
    arr->len = new_len;
    /* The vector now owns the digits. Release only the temporary slots. */
    free(tail);
    return 1;
}

void bigint_array_free(BigIntArray *arr)
{
    /* if: comprueba arr == NULL antes de ejecutar esta rama. */
    if (arr == NULL)
        return;

    /* if: comprueba arr->items != NULL antes de ejecutar esta rama. */
    if (arr->items != NULL)
    {
        /* for: itera segun size_t i = 0; i < arr->len; i++ para recorrer el bloque. */
        for (size_t i = 0; i < arr->len; i++)
            bigint_free(&arr->items[i]);
    }

    /* if: comprueba arr->storage != NULL antes de ejecutar esta rama. */
    if (arr->storage != NULL)
    {
        liberar(&arr->storage);
    }
    /* if: comprueba arr->items != NULL antes de continuar con esta alternativa. */
    else if (arr->items != NULL)
    {
        free(arr->items);
    }

    arr->items = NULL;
    arr->len = 0;
    arr->storage = NULL;
}
