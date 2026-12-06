#ifndef INVENTORY_CLI_H
#define INVENTORY_CLI_H

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "moneda_gestion.h"
#include "progvoraz_locale.h"

static int cli_error(const char *message)
{
    fprintf(stderr, "%s\n", message);
    return 2;
}

static int cli_load_inventory(const char *key, BigIntArray *denom, BigIntArray *stock)
{
    return key && cargar_denominaciones_moneda(key, denom) &&
           cargar_stock_moneda(key, stock) && validar_vectores_moneda(denom, stock);
}

static int cli_total(const BigIntArray *denom, const BigIntArray *counts, BigInt *total)
{
    if (!bigint_init(total, "0"))
        return 0;
    for (size_t i = 0; i < denom->len; ++i)
    {
        BigInt product = {0};
        int ok = bigint_multiply(&denom->items[i], &counts->items[i], &product) &&
                 bigint_add(total, &product, total);
        bigint_free(&product);
        if (!ok)
            return 0;
    }
    return 1;
}

static int cli_summary(const char *currency)
{
    const char *key = progvoraz_map_currency_key(currency);
    BigIntArray denom = {0}, stock = {0};
    BigInt pieces = {0}, total = {0};
    int ok = cli_load_inventory(key, &denom, &stock) &&
             bigint_init(&pieces, "0") && cli_total(&denom, &stock, &total);
    for (size_t i = 0; ok && i < stock.len; ++i)
        ok = bigint_add(&pieces, &stock.items[i], &pieces);
    if (ok)
        printf("Moneda=%s Denominaciones=%zu Min=%s Max=%s Piezas=%s ValorCentimos=%s\n",
               key, denom.len, denom.items[denom.len - 1].digits, denom.items[0].digits,
               pieces.digits, total.digits);
    bigint_free(&pieces);
    bigint_free(&total);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    return ok ? 0 : cli_error("Moneda inexistente o inventario inconsistente");
}

static int cli_parse_counts(const char *input, size_t count, BigIntArray *out)
{
    if (!bigint_array_create(out, count))
        return 0;
    for (size_t i = 0; i < count; ++i)
    {
        size_t len = strspn(input, "0123456789");
        if (!len || input[len] != (i + 1 == count ? '\0' : ','))
            return 0;
        char *digits = (char *)malloc(len + 1);
        if (!digits)
            return 0;
        memcpy(digits, input, len);
        digits[len] = '\0';
        int ok = bigint_init(&out->items[i], digits);
        free(digits);
        if (!ok)
            return 0;
        input += len + (i + 1 < count);
    }
    return 1;
}

static int cli_specific(const char *currency, const char *incoming, const char *outgoing,
                        int use_stock)
{
    const char *key = progvoraz_map_currency_key(currency);
    BigIntArray denom = {0}, stock = {0}, received = {0}, returned = {0}, updated = {0};
    BigInt in_value = {0}, out_value = {0};
    int ok = cli_load_inventory(key, &denom, &stock) &&
             cli_parse_counts(incoming, denom.len, &received) &&
             cli_parse_counts(outgoing, denom.len, &returned) &&
             cli_total(&denom, &received, &in_value) &&
             cli_total(&denom, &returned, &out_value) &&
             bigint_compare(&in_value, &out_value) == 0;
    if (ok && use_stock)
        ok = intercambiar_stock_moneda_transaccional(key, &received, &returned, &updated);
    if (ok)
    {
        const BigIntArray *balance = use_stock ? &updated : &stock;
        printf("OK moneda=%s total_centimos=%s\n", key, in_value.digits);
        for (size_t i = 0; i < denom.len; ++i)
            printf("%s recibido=%s entregado=%s stock=%s\n",
                   denom.items[i].digits, received.items[i].digits,
                   returned.items[i].digits, balance->items[i].digits);
    }
    bigint_free(&in_value);
    bigint_free(&out_value);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&received);
    bigint_array_free(&returned);
    bigint_array_free(&updated);
    return ok ? 0 : cli_error("Importes distintos, cantidades invalidas o error de inventario");
}

static int cli_history(const char *raw_limit)
{
    size_t limit = 100;
    if (raw_limit)
    {
        if (!*raw_limit || raw_limit[strspn(raw_limit, "0123456789")])
            return cli_error("Limite de historial permitido: 1-1000");
        unsigned long n = strtoul(raw_limit, NULL, 10);
        if (n < 1 || n > 1000)
            return cli_error("Limite de historial permitido: 1-1000");
        limit = (size_t)n;
    }
    FILE *file = fopen("historial.txt", "r");
    if (!file)
        return errno == ENOENT ? 0 : cli_error("No se pudo leer historial.txt");

    char **recent = (char **)calloc(limit, sizeof(*recent));
    char *line = NULL;
    size_t len = 0, capacity = 0, used = 0, next = 0;
    int ok = recent != NULL;
    while (ok)
    {
        int c = fgetc(file);
        if (c == EOF && !len)
            break;
        if (c == '\n' || c == EOF)
        {
            if (len && line[len - 1] == '\r')
                --len;
            char *entry = (char *)malloc(len + 1);
            if (!entry)
            {
                ok = 0;
                break;
            }
            if (len)
                memcpy(entry, line, len);
            entry[len] = '\0';
            free(recent[next]);
            recent[next] = entry;
            next = (next + 1) % limit;
            if (used < limit)
                ++used;
            len = 0;
            if (c == EOF)
                break;
        }
        else
        {
            if (len == capacity)
            {
                if (capacity > SIZE_MAX / 2)
                {
                    ok = 0;
                    break;
                }
                size_t new_capacity = capacity ? capacity * 2 : 256;
                char *grown = (char *)realloc(line, new_capacity);
                if (!grown)
                {
                    ok = 0;
                    break;
                }
                line = grown;
                capacity = new_capacity;
            }
            line[len++] = (char)c;
        }
    }
    ok = ok && !ferror(file);
    if (fclose(file) != 0)
        ok = 0;
    if (ok)
        for (size_t i = 0; i < used; ++i)
            puts(recent[(next + limit - used + i) % limit]);
    if (recent)
        for (size_t i = 0; i < limit; ++i)
            free(recent[i]);
    free(recent);
    free(line);
    return ok ? 0 : cli_error("No se pudo leer historial.txt");
}

#endif
