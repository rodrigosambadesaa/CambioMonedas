#include "moneda_gestion.h"
#include "bigint.h"
#include <stdio.h>
#include <string.h>

/* Test-only executable: replace a currency with a uniform, arbitrary-size
 * stock amount. Production code stays in moneda_gestion.c.
 */
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4)
        return 2;
    BigIntArray stock = {0};
    BigInt amount = {0};
    int ok = 0;
    if (!cargar_stock_moneda(argv[1], &stock) || !bigint_init(&amount, argv[2]))
        goto cleanup;
    if (argc == 4 && strcmp(argv[3], "--increment") == 0)
    {
        ok = ajustar_stock_moneda_transaccional(argv[1], 0, &amount, 1, &stock);
        goto cleanup;
    }
    if (argc == 4 && strcmp(argv[3], "--decrement") == 0)
    {
        ok = ajustar_stock_moneda_transaccional(argv[1], 0, &amount, 0, &stock);
        goto cleanup;
    }
    if (argc == 4 && strcmp(argv[3], "--batch-add") == 0)
    {
        BigIntArray counts = {0};
        if (bigint_array_create(&counts, stock.len))
        {
            ok = 1;
            for (size_t i = 0; i < counts.len; ++i)
                if (!bigint_array_set(&counts, i, &amount))
                {
                    ok = 0;
                    break;
                }
            if (ok)
                ok = ajustar_stock_lote_transaccional(argv[1], &counts, 1, &stock);
        }
        bigint_array_free(&counts);
        goto cleanup;
    }
    if (argc == 4 && strcmp(argv[3], "--consume") == 0)
    {
        BigIntArray counts = {0};
        if (bigint_array_create(&counts, stock.len) && bigint_array_set(&counts, 0, &amount))
            ok = consumir_stock_moneda_transaccional(argv[1], &counts, &stock);
        bigint_array_free(&counts);
        goto cleanup;
    }
    if (argc == 4 && strcmp(argv[3], "--exchange") == 0)
    {
        BigIntArray received = {0}, returned = {0};
        BigInt five = {0}, total = {0};
        if (stock.len == 3 && bigint_array_create(&received, 3) &&
            bigint_array_create(&returned, 3) && bigint_init(&five, "5") &&
            bigint_multiply(&amount, &five, &total) && bigint_array_set(&received, 0, &amount) &&
            bigint_array_set(&returned, 2, &total))
            ok = intercambiar_stock_moneda_transaccional(argv[1], &received, &returned, &stock);
        bigint_free(&five);
        bigint_free(&total);
        bigint_array_free(&received);
        bigint_array_free(&returned);
        goto cleanup;
    }
    for (size_t i = 0; i < stock.len; ++i)
        if (!bigint_array_set(&stock, i, &amount))
            goto cleanup;

    if (argc == 4 && strcmp(argv[3], "--short") == 0)
    {
        /* A malformed denomination count must always be rejected. */
        size_t original_length = stock.len;
        stock.len--;
        int accepted = actualizar_stock_moneda(argv[1], &stock);
        stock.len = original_length;
        ok = !accepted;
    }
    else
    {
        ok = actualizar_stock_moneda(argv[1], &stock);
    }
cleanup:
    bigint_free(&amount);
    bigint_array_free(&stock);
    return ok ? 0 : 1;
}
