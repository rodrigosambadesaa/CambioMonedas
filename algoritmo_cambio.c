#include "algoritmo_cambio.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define DP_MONTO_MAX ((size_t)50000)
/* With <=8 types the bounded-stock DP choice table remains <=12.8 MiB. */
#define DP_MONTO_MAX_SMALL_ALPHABET ((size_t)200000)
#define DP_NO_APLICA (-1)
#define DP_SIN_SOLUCION 0
#define DP_OK 1

/* funcion bigint_a_size_limitado: contiene la logica principal de esta operacion. */
static int bigint_a_size_limitado(const BigInt *n, size_t limite, size_t *valor_out)
{
    size_t valor = 0;
    const char *p;

    /* if: comprueba n == NULL || n->digits == NULL || valor_out == NULL antes de ejecutar esta rama. */
    if (n == NULL || n->digits == NULL || valor_out == NULL)
        return 0;

    /* for: itera segun p = n->digits; *p != '\0'; p++ para recorrer el bloque. */
    for (p = n->digits; *p != '\0'; p++)
    {
        unsigned int digito;

        /* if: comprueba *p < '0' || *p > '9' antes de ejecutar esta rama. */
        if (*p < '0' || *p > '9')
            return 0;

        digito = (unsigned int)(*p - '0');
        /* if: comprueba valor > limite / 10 || (valor == limite / 10 && digito > limite % 10) antes de ejecutar esta rama. */
        if (valor > limite / 10 || (valor == limite / 10 && digito > limite % 10))
            return 0;

        valor = valor * 10 + digito;
    }

    *valor_out = valor;
    return 1;
}

/* funcion bigint_a_size_con_tope: contiene la logica principal de esta operacion. */
static int bigint_a_size_con_tope(const BigInt *n, size_t tope, size_t *valor_out)
{
    size_t valor = 0;
    const char *p;

    /* if: comprueba n == NULL || n->digits == NULL || valor_out == NULL antes de ejecutar esta rama. */
    if (n == NULL || n->digits == NULL || valor_out == NULL)
        return 0;

    /* for: itera segun p = n->digits; *p != '\0'; p++ para recorrer el bloque. */
    for (p = n->digits; *p != '\0'; p++)
    {
        unsigned int digito;

        /* if: comprueba *p < '0' || *p > '9' antes de ejecutar esta rama. */
        if (*p < '0' || *p > '9')
            return 0;

        digito = (unsigned int)(*p - '0');
        /* if: comprueba valor > tope / 10 || (valor == tope / 10 && digito > tope % 10) antes de ejecutar esta rama. */
        if (valor > tope / 10 || (valor == tope / 10 && digito > tope % 10))
        {
            *valor_out = tope;
            return 1;
        }

        valor = valor * 10 + digito;
    }

    *valor_out = valor;
    return 1;
}

/* funcion size_a_bigint: contiene la logica principal de esta operacion. */
static int size_a_bigint(size_t valor, BigInt *out)
{
    char texto[32];

    /* if: comprueba out == NULL antes de ejecutar esta rama. */
    if (out == NULL)
        return 0;

    snprintf(texto, sizeof(texto), "%zu", valor);
    return bigint_init(out, texto);
}

/* funcion cargar_solucion_size: contiene la logica principal de esta operacion. */
static int cargar_solucion_size(const size_t *cantidades, size_t len, BigIntArray *solucion)
{
    size_t i;

    /* if: comprueba cantidades == NULL || solucion == NULL || len == 0 antes de ejecutar esta rama. */
    if (cantidades == NULL || solucion == NULL || len == 0)
        return 0;

    /* if: comprueba !bigint_array_create(solucion, len) antes de ejecutar esta rama. */
    if (!bigint_array_create(solucion, len))
        return 0;

    /* for: itera segun i = 0; i < len; i++ para recorrer el bloque. */
    for (i = 0; i < len; i++)
    {
        BigInt tmp = {0};

        /* if: comprueba !size_a_bigint(cantidades[i], &tmp) || antes de ejecutar esta rama. */
        if (!size_a_bigint(cantidades[i], &tmp) || !bigint_array_set(solucion, i, &tmp))
        {
            bigint_free(&tmp);
            bigint_array_free(solucion);
            return 0;
        }

        bigint_free(&tmp);
    }

    return 1;
}

/* funcion calcular_dp_ilimitado: contiene la logica principal de esta operacion. */
static int calcular_dp_ilimitado(const BigInt *monto, const BigIntArray *denom,
                                 BigIntArray *solucion)
{
    const size_t inf = ((size_t)-1) / 4;
    size_t amount;
    size_t *valores = NULL;
    size_t *dp = NULL;
    size_t *previo = NULL;
    size_t *moneda = NULL;
    size_t *cantidades = NULL;
    size_t i;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    const size_t max_dp_amount =
        (denom != NULL && denom->len <= 8) ? DP_MONTO_MAX_SMALL_ALPHABET : DP_MONTO_MAX;
    if (!bigint_a_size_limitado(monto, max_dp_amount, &amount))
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    dp = (size_t *)malloc((amount + 1) * sizeof(size_t));
    previo = (size_t *)malloc((amount + 1) * sizeof(size_t));
    moneda = (size_t *)malloc((amount + 1) * sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));

    /* if: comprueba valores == NULL || dp == NULL || previo == NULL || moneda == NULL ||... antes de ejecutar esta rama. */
    if (valores == NULL || dp == NULL || previo == NULL || moneda == NULL || cantidades == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]))
            goto cleanup;
    }

    /* for: itera segun i = 0; i <= amount; i++ para recorrer el bloque. */
    for (i = 0; i <= amount; i++)
    {
        dp[i] = inf;
        previo[i] = 0;
        moneda[i] = denom->len;
    }

    dp[0] = 0;

    /* for: itera segun i = 1; i <= amount; i++ para recorrer el bloque. */
    for (i = 1; i <= amount; i++)
    {
        size_t j;

        /* for: itera segun j = 0; j < denom->len; j++ para recorrer el bloque. */
        for (j = 0; j < denom->len; j++)
        {
            size_t valor = valores[j];

            /* if: comprueba valor == 0 || valor > i || dp[i - valor] == inf antes de ejecutar esta rama. */
            if (valor == 0 || valor > i || dp[i - valor] == inf)
                continue;

            /* if: comprueba dp[i - valor] + 1 < dp[i] antes de ejecutar esta rama. */
            if (dp[i - valor] + 1 < dp[i])
            {
                dp[i] = dp[i - valor] + 1;
                previo[i] = i - valor;
                moneda[i] = j;
            }
        }
    }

    /* if: comprueba dp[amount] == inf antes de ejecutar esta rama. */
    if (dp[amount] == inf)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /* for: itera segun i = amount; i > 0; para recorrer el bloque. */
    for (i = amount; i > 0;)
    {
        size_t idx = moneda[i];

        /* if: comprueba idx >= denom->len || previo[i] >= i antes de ejecutar esta rama. */
        if (idx >= denom->len || previo[i] >= i)
            goto cleanup;

        cantidades[idx]++;
        i = previo[i];
    }

    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(dp);
    free(previo);
    free(moneda);
    free(cantidades);
    return resultado;
}

/* funcion calcular_dp_stock: contiene la logica principal de esta operacion. */
static int calcular_dp_stock(const BigInt *monto, const BigIntArray *denom,
                             const BigIntArray *stock, BigIntArray *solucion)
{
    const size_t inf = ((size_t)-1) / 4;
    size_t amount;
    size_t estados;
    size_t *valores = NULL;
    size_t *topes = NULL;
    size_t *prev_dp = NULL;
    size_t *curr_dp = NULL;
    size_t *choice = NULL;
    size_t *cantidades = NULL;
    size_t *cola_pos = NULL;
    long long *cola_score = NULL;
    size_t i;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    const size_t max_dp_amount =
        (denom != NULL && denom->len <= 8) ? DP_MONTO_MAX_SMALL_ALPHABET : DP_MONTO_MAX;
    if (!bigint_a_size_limitado(monto, max_dp_amount, &amount))
        return DP_NO_APLICA;

    /* if: comprueba denom->len > ((size_t)-1) / (amount + 1) antes de ejecutar esta rama. */
    if (denom->len > ((size_t)-1) / (amount + 1))
        return DP_NO_APLICA;

    estados = denom->len * (amount + 1);
    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    topes = (size_t *)calloc(denom->len, sizeof(size_t));
    prev_dp = (size_t *)malloc((amount + 1) * sizeof(size_t));
    curr_dp = (size_t *)malloc((amount + 1) * sizeof(size_t));
    choice = (size_t *)calloc(estados, sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    cola_pos = (size_t *)malloc((amount + 1) * sizeof(size_t));
    cola_score = (long long *)malloc((amount + 1) * sizeof(long long));

    /* if: comprueba valores == NULL || topes == NULL || prev_dp == NULL || curr_dp == NUL... antes de ejecutar esta rama. */
    if (valores == NULL || topes == NULL || prev_dp == NULL || curr_dp == NULL || choice == NULL ||
        cantidades == NULL || cola_pos == NULL || cola_score == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) || antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) ||
            !bigint_a_size_con_tope(&stock->items[i], amount, &topes[i]))
        {
            goto cleanup;
        }
    }

    /* for: itera segun i = 0; i <= amount; i++ para recorrer el bloque. */
    for (i = 0; i <= amount; i++)
        prev_dp[i] = inf;
    prev_dp[0] = 0;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        size_t valor = valores[i];
        size_t max_usos = 0;
        size_t v;

        /* for: itera segun v = 0; v <= amount; v++ para recorrer el bloque. */
        for (v = 0; v <= amount; v++)
            curr_dp[v] = inf;

        /* if: comprueba valor > 0 && valor <= amount antes de ejecutar esta rama. */
        if (valor > 0 && valor <= amount)
        {
            max_usos = amount / valor;
            /* if: comprueba topes[i] < max_usos antes de ejecutar esta rama. */
            if (topes[i] < max_usos)
                max_usos = topes[i];
        }

        /* if: comprueba max_usos == 0 antes de ejecutar esta rama. */
        if (max_usos == 0)
        {
            /* for: itera segun v = 0; v <= amount; v++ para recorrer el bloque. */
            for (v = 0; v <= amount; v++)
                curr_dp[v] = prev_dp[v];
        }
        else
        {
            size_t residuo;

            /* Cola monotona por residuo: evita iterar una vez por cada unidad de stock. */
            /* for: itera segun residuo = 0; residuo < valor && residuo <= amount; residuo++ para recorrer el bloque. */
            for (residuo = 0; residuo < valor && residuo <= amount; residuo++)
            {
                size_t cabeza = 0;
                size_t cola = 0;
                size_t m = 0;

                /* for: itera segun v = residuo; v <= amount; v += valor, m++ para recorrer el bloque. */
                for (v = residuo; v <= amount; v += valor, m++)
                {
                    /* if: comprueba prev_dp[v] != inf antes de ejecutar esta rama. */
                    if (prev_dp[v] != inf)
                    {
                        long long score = (long long)prev_dp[v] - (long long)m;

                        /* while: repite el bloque mientras se cumpla cola > cabeza && cola_score[cola - 1] >= score. */
                        while (cola > cabeza && cola_score[cola - 1] >= score)
                            cola--;

                        cola_pos[cola] = m;
                        cola_score[cola] = score;
                        cola++;
                    }

                    /* while: repite el bloque mientras se cumpla cola > cabeza && cola_pos[cabeza] + max_usos < m. */
                    while (cola > cabeza && cola_pos[cabeza] + max_usos < m)
                        cabeza++;

                    /* if: comprueba cola > cabeza antes de ejecutar esta rama. */
                    if (cola > cabeza)
                    {
                        size_t usos = m - cola_pos[cabeza];
                        size_t candidato = (size_t)(cola_score[cabeza] + (long long)m);

                        curr_dp[v] = candidato;
                        choice[i * (amount + 1) + v] = usos;
                    }
                }
            }
        }

        {
            size_t *tmp = prev_dp;
            prev_dp = curr_dp;
            curr_dp = tmp;
        }
    }

    /* if: comprueba prev_dp[amount] == inf antes de ejecutar esta rama. */
    if (prev_dp[amount] == inf)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /*
     * The DP choice table has a fixed row stride of original_amount + 1.
     * Reconstruction changes the remaining amount, not the table stride.
     */
    {
        const size_t stride = amount + 1;
        size_t remaining = amount;

        for (i = denom->len; i > 0; i--)
        {
            size_t idx = i - 1;
            size_t uses = choice[idx * stride + remaining];

            /* Reject corrupt predecessors rather than underflowing remaining. */
            if ((valores[idx] == 0 && uses != 0) ||
                (valores[idx] != 0 && uses > remaining / valores[idx]))
                goto cleanup;

            cantidades[idx] = uses;
            remaining -= uses * valores[idx];
        }

        if (remaining != 0)
            goto cleanup;
    }

    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(topes);
    free(prev_dp);
    free(curr_dp);
    free(choice);
    free(cantidades);
    free(cola_pos);
    free(cola_score);
    return resultado;
}

/* funcion calcular_dp_ilimitado_rango: contiene la logica principal de esta operacion. */
static int calcular_dp_ilimitado_rango(const BigInt *monto, const BigIntArray *denom,
                                       size_t min_monedas, size_t max_monedas,
                                       BigIntArray *solucion)
{
    size_t amount;
    size_t stride;
    size_t estados;
    size_t *valores = NULL;
    size_t *cantidades = NULL;
    unsigned char *alcanzable = NULL;
    size_t *prev_monto = NULL;
    size_t *moneda = NULL;
    size_t min_valor = (size_t)-1;
    size_t i;
    size_t k;
    size_t objetivo_k = (size_t)-1;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount))
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    /* if: comprueba valores == NULL || cantidades == NULL antes de ejecutar esta rama. */
    if (valores == NULL || cantidades == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]))
            goto cleanup;

        /* if: comprueba valores[i] > 0 && valores[i] < min_valor antes de ejecutar esta rama. */
        if (valores[i] > 0 && valores[i] < min_valor)
            min_valor = valores[i];
    }

    /* if: comprueba amount == 0 antes de ejecutar esta rama. */
    if (amount == 0)
    {
        /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
        if (min_monedas == 0)
        {
            resultado =
                cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;
        }
        else
        {
            resultado = DP_SIN_SOLUCION;
        }
        goto cleanup;
    }

    /* if: comprueba min_valor == (size_t)-1 antes de ejecutar esta rama. */
    if (min_valor == (size_t)-1)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t tope_natural = amount / min_valor;
        /* if: comprueba max_monedas > tope_natural antes de ejecutar esta rama. */
        if (max_monedas > tope_natural)
            max_monedas = tope_natural;
    }

    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /* if: comprueba max_monedas > ((size_t)-1) / (amount + 1) - 1 antes de ejecutar esta rama. */
    if (max_monedas > ((size_t)-1) / (amount + 1) - 1)
        goto cleanup;

    stride = amount + 1;
    estados = (max_monedas + 1) * stride;
    if (estados > SIZE_MAX / sizeof(size_t))
        goto cleanup;

    alcanzable = (unsigned char *)calloc(estados, sizeof(unsigned char));
    prev_monto = (size_t *)malloc(estados * sizeof(size_t));
    moneda = (size_t *)malloc(estados * sizeof(size_t));
    /* if: comprueba alcanzable == NULL || prev_monto == NULL || moneda == NULL antes de ejecutar esta rama. */
    if (alcanzable == NULL || prev_monto == NULL || moneda == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < estados; i++ para recorrer el bloque. */
    for (i = 0; i < estados; i++)
    {
        prev_monto[i] = 0;
        moneda[i] = denom->len;
    }

    alcanzable[0] = 1;
    /* for: itera segun k = 1; k <= max_monedas; k++ para recorrer el bloque. */
    for (k = 1; k <= max_monedas; k++)
    {
        size_t monto_k;

        /* for: itera segun monto_k = 0; monto_k <= amount; monto_k++ para recorrer el bloque. */
        for (monto_k = 0; monto_k <= amount; monto_k++)
        {
            size_t j;
            size_t idx = k * stride + monto_k;

            /* for: itera segun j = 0; j < denom->len; j++ para recorrer el bloque. */
            for (j = 0; j < denom->len; j++)
            {
                size_t valor = valores[j];
                size_t idx_prev;

                /* if: comprueba valor == 0 || valor > monto_k antes de ejecutar esta rama. */
                if (valor == 0 || valor > monto_k)
                    continue;

                idx_prev = (k - 1) * stride + (monto_k - valor);
                /* if: comprueba !alcanzable[idx_prev] antes de ejecutar esta rama. */
                if (!alcanzable[idx_prev])
                    continue;

                alcanzable[idx] = 1;
                prev_monto[idx] = monto_k - valor;
                moneda[idx] = j;
                break;
            }
        }
    }

    /* for: itera segun k = min_monedas; k <= max_monedas; k++ para recorrer el bloque. */
    for (k = min_monedas; k <= max_monedas; k++)
    {
        /* if: comprueba alcanzable[k * stride + amount] antes de ejecutar esta rama. */
        if (alcanzable[k * stride + amount])
        {
            objetivo_k = k;
            break;
        }
    }

    /* if: comprueba objetivo_k == (size_t)-1 antes de ejecutar esta rama. */
    if (objetivo_k == (size_t)-1)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t monto_actual = amount;
        size_t k_actual = objetivo_k;

        /* while: repite el bloque mientras se cumpla k_actual > 0. */
        while (k_actual > 0)
        {
            size_t idx = k_actual * stride + monto_actual;
            size_t j = moneda[idx];

            /* if: comprueba j >= denom->len || prev_monto[idx] > monto_actual antes de ejecutar esta rama. */
            if (j >= denom->len || prev_monto[idx] > monto_actual)
                goto cleanup;

            cantidades[j]++;
            monto_actual = prev_monto[idx];
            k_actual--;
        }

        /* if: comprueba monto_actual != 0 antes de ejecutar esta rama. */
        if (monto_actual != 0)
            goto cleanup;
    }

    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(cantidades);
    free(alcanzable);
    free(prev_monto);
    free(moneda);
    return resultado;
}

typedef struct
{
    size_t idx_denom;
    size_t monedas;
    size_t valor;
} DPItemStock;

/* funcion push_item_stock: contiene la logica principal de esta operacion. */
static int push_item_stock(DPItemStock **items, size_t *len, size_t *cap, size_t idx_denom,
                           size_t monedas, size_t valor)
{
    DPItemStock *nuevo;

    /* if: comprueba items == NULL || len == NULL || cap == NULL antes de ejecutar esta rama. */
    if (items == NULL || len == NULL || cap == NULL)
        return 0;

    /* if: comprueba *len >= *cap antes de ejecutar esta rama. */
    if (*len >= *cap)
    {
        size_t nueva_cap = (*cap == 0) ? 16 : (*cap * 2);
        /* if: comprueba nueva_cap < *cap antes de ejecutar esta rama. */
        if (nueva_cap < *cap)
            return 0;
        nuevo = (DPItemStock *)realloc(*items, nueva_cap * sizeof(DPItemStock));
        /* if: comprueba nuevo == NULL antes de ejecutar esta rama. */
        if (nuevo == NULL)
            return 0;
        *items = nuevo;
        *cap = nueva_cap;
    }

    (*items)[*len].idx_denom = idx_denom;
    (*items)[*len].monedas = monedas;
    (*items)[*len].valor = valor;
    (*len)++;
    return 1;
}

/* funcion calcular_dp_stock_rango: contiene la logica principal de esta operacion. */
static int calcular_dp_stock_rango(const BigInt *monto, const BigIntArray *denom,
                                   const BigIntArray *stock, size_t min_monedas, size_t max_monedas,
                                   BigIntArray *solucion)
{
    size_t amount;
    size_t stride;
    size_t estados;
    size_t *valores = NULL;
    size_t *topes = NULL;
    size_t *cantidades = NULL;
    unsigned char *alcanzable = NULL;
    size_t *prev_k = NULL;
    size_t *prev_monto = NULL;
    size_t *item_usado = NULL;
    DPItemStock *items = NULL;
    size_t items_len = 0;
    size_t items_cap = 0;
    size_t i;
    size_t objetivo_k = (size_t)-1;
    size_t tope_monedas = 0;
    const size_t invalid = (size_t)-1;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount))
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    topes = (size_t *)calloc(denom->len, sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    /* if: comprueba valores == NULL || topes == NULL || cantidades == NULL antes de ejecutar esta rama. */
    if (valores == NULL || topes == NULL || cantidades == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        size_t cap_uso;

        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) || antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) ||
            !bigint_a_size_con_tope(&stock->items[i], amount, &topes[i]))
        {
            goto cleanup;
        }

        /* if: comprueba valores[i] == 0 antes de ejecutar esta rama. */
        if (valores[i] == 0)
            continue;

        cap_uso = topes[i];
        /* if: comprueba valores[i] > 0 antes de ejecutar esta rama. */
        if (valores[i] > 0)
        {
            size_t cap_por_monto = amount / valores[i];
            /* if: comprueba cap_por_monto < cap_uso antes de ejecutar esta rama. */
            if (cap_por_monto < cap_uso)
                cap_uso = cap_por_monto;
        }

        tope_monedas += cap_uso;
    }

    /* if: comprueba amount == 0 antes de ejecutar esta rama. */
    if (amount == 0)
    {
        /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
        if (min_monedas == 0)
        {
            resultado =
                cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;
        }
        else
        {
            resultado = DP_SIN_SOLUCION;
        }
        goto cleanup;
    }

    /* if: comprueba max_monedas > tope_monedas antes de ejecutar esta rama. */
    if (max_monedas > tope_monedas)
        max_monedas = tope_monedas;

    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        size_t cap_uso;
        size_t chunk = 1;

        /* if: comprueba valores[i] == 0 antes de ejecutar esta rama. */
        if (valores[i] == 0)
            continue;

        cap_uso = topes[i];
        {
            size_t cap_por_monto = amount / valores[i];
            /* if: comprueba cap_por_monto < cap_uso antes de ejecutar esta rama. */
            if (cap_por_monto < cap_uso)
                cap_uso = cap_por_monto;
        }
        /* if: comprueba cap_uso > max_monedas antes de ejecutar esta rama. */
        if (cap_uso > max_monedas)
            cap_uso = max_monedas;

        /* while: repite el bloque mientras se cumpla cap_uso > 0. */
        while (cap_uso > 0)
        {
            size_t take = (chunk < cap_uso) ? chunk : cap_uso;
            size_t valor_item = take * valores[i];

            /* if: comprueba !push_item_stock(&items, &items_len, &items_cap, i, take, valor_item) antes de ejecutar esta rama. */
            if (!push_item_stock(&items, &items_len, &items_cap, i, take, valor_item))
                goto cleanup;

            cap_uso -= take;
            /* if: comprueba chunk <= ((size_t)-1) / 2 antes de ejecutar esta rama. */
            if (chunk <= ((size_t)-1) / 2)
                chunk *= 2;
            else
                chunk = cap_uso;
        }
    }

    /* if: comprueba max_monedas > ((size_t)-1) / (amount + 1) - 1 antes de ejecutar esta rama. */
    if (max_monedas > ((size_t)-1) / (amount + 1) - 1)
        goto cleanup;

    stride = amount + 1;
    estados = (max_monedas + 1) * stride;
    if (estados > SIZE_MAX / sizeof(size_t))
        goto cleanup;

    alcanzable = (unsigned char *)calloc(estados, sizeof(unsigned char));
    prev_k = (size_t *)malloc(estados * sizeof(size_t));
    prev_monto = (size_t *)malloc(estados * sizeof(size_t));
    item_usado = (size_t *)malloc(estados * sizeof(size_t));
    /* if: comprueba alcanzable == NULL || prev_k == NULL || prev_monto == NULL || item_us... antes de ejecutar esta rama. */
    if (alcanzable == NULL || prev_k == NULL || prev_monto == NULL || item_usado == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < estados; i++ para recorrer el bloque. */
    for (i = 0; i < estados; i++)
    {
        prev_k[i] = invalid;
        prev_monto[i] = 0;
        item_usado[i] = invalid;
    }

    alcanzable[0] = 1;
    /* for: itera segun i = 0; i < items_len; i++ para recorrer el bloque. */
    for (i = 0; i < items_len; i++)
    {
        size_t k;
        size_t valor_item = items[i].valor;
        size_t monedas_item = items[i].monedas;

        /* for: itera segun k = max_monedas + 1; k > monedas_item; para recorrer el bloque. */
        for (k = max_monedas + 1; k > monedas_item;)
        {
            size_t kk = k - 1;
            size_t m;

            /* for: itera segun m = amount + 1; m > valor_item; para recorrer el bloque. */
            for (m = amount + 1; m > valor_item;)
            {
                size_t mm = m - 1;
                size_t idx = kk * stride + mm;
                size_t idx_prev = (kk - monedas_item) * stride + (mm - valor_item);

                /* if: comprueba !alcanzable[idx] && alcanzable[idx_prev] antes de ejecutar esta rama. */
                if (!alcanzable[idx] && alcanzable[idx_prev])
                {
                    alcanzable[idx] = 1;
                    prev_k[idx] = kk - monedas_item;
                    prev_monto[idx] = mm - valor_item;
                    item_usado[idx] = i;
                }

                m--;
            }

            k--;
        }
    }

    /* for: itera segun i = min_monedas; i <= max_monedas; i++ para recorrer el bloque. */
    for (i = min_monedas; i <= max_monedas; i++)
    {
        /* if: comprueba alcanzable[i * stride + amount] antes de ejecutar esta rama. */
        if (alcanzable[i * stride + amount])
        {
            objetivo_k = i;
            break;
        }
    }

    /* if: comprueba objetivo_k == (size_t)-1 antes de ejecutar esta rama. */
    if (objetivo_k == (size_t)-1)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t k_actual = objetivo_k;
        size_t monto_actual = amount;

        /* while: repite el bloque mientras se cumpla k_actual > 0. */
        while (k_actual > 0)
        {
            size_t idx = k_actual * stride + monto_actual;
            size_t idx_item = item_usado[idx];

            /* if: comprueba idx_item == invalid || idx_item >= items_len antes de ejecutar esta rama. */
            if (idx_item == invalid || idx_item >= items_len)
                goto cleanup;

            cantidades[items[idx_item].idx_denom] += items[idx_item].monedas;
            monto_actual = prev_monto[idx];
            k_actual = prev_k[idx];
        }

        /* if: comprueba monto_actual != 0 antes de ejecutar esta rama. */
        if (monto_actual != 0)
            goto cleanup;
    }

    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(topes);
    free(cantidades);
    free(alcanzable);
    free(prev_k);
    free(prev_monto);
    free(item_usado);
    free(items);
    return resultado;
}

/* Maximum-piece DP for an unlimited nearest-change request with a lower
 * coin-count bound and no upper bound. Only the maximum count per sum is
 * needed: a sum is feasible iff at least one representation has >= minimum
 * pieces, which is equivalent to its maximum attainable count being >= it.
 * This reduces O(amount * coin_count) storage to O(amount).
 */
static int calcular_dp_ilimitado_cercano_minimo(const BigIntArray *denom, size_t amount,
                                                size_t min_monedas, size_t *monto_cubierto,
                                                BigIntArray *solucion)
{
    size_t *valores = NULL, *max_piezas = NULL, *prev_monto = NULL;
    size_t *moneda = NULL, *cantidades = NULL;
    size_t i, objetivo = amount;
    int resultado = DP_NO_APLICA;
    if (!denom || !denom->items || !denom->len || !monto_cubierto || !solucion || min_monedas == 0)
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    max_piezas = (size_t *)malloc((amount + 1) * sizeof(size_t));
    prev_monto = (size_t *)calloc(amount + 1, sizeof(size_t));
    moneda = (size_t *)malloc((amount + 1) * sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    if (!valores || !max_piezas || !prev_monto || !moneda || !cantidades)
        goto cleanup;

    for (i = 0; i < denom->len; ++i)
    {
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) || valores[i] == 0)
            goto cleanup;
    }
    for (i = 0; i <= amount; ++i)
    {
        max_piezas[i] = SIZE_MAX;
        moneda[i] = denom->len;
    }
    max_piezas[0] = 0;
    for (size_t sum = 1; sum <= amount; ++sum)
    {
        for (i = 0; i < denom->len; ++i)
        {
            size_t value = valores[i];
            if (value > sum || max_piezas[sum - value] == SIZE_MAX)
                continue;
            size_t candidate = max_piezas[sum - value] + 1;
            if (max_piezas[sum] == SIZE_MAX || candidate > max_piezas[sum])
            {
                max_piezas[sum] = candidate;
                prev_monto[sum] = sum - value;
                moneda[sum] = i;
            }
        }
    }

    while (objetivo > 0 && (max_piezas[objetivo] == SIZE_MAX || max_piezas[objetivo] < min_monedas))
        --objetivo;
    if (objetivo == 0)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }
    for (size_t sum = objetivo; sum > 0; sum = prev_monto[sum])
    {
        if (moneda[sum] >= denom->len || prev_monto[sum] >= sum)
            goto cleanup;
        ++cantidades[moneda[sum]];
    }
    if (!cargar_solucion_size(cantidades, denom->len, solucion))
        goto cleanup;
    *monto_cubierto = objetivo;
    resultado = DP_OK;

cleanup:
    free(valores);
    free(max_piezas);
    free(prev_monto);
    free(moneda);
    free(cantidades);
    return resultado;
}

/* funcion calcular_dp_ilimitado_cercano_rango: contiene la logica principal de esta operacion. */
static int calcular_dp_ilimitado_cercano_rango(const BigInt *monto, const BigIntArray *denom,
                                               size_t min_monedas, size_t max_monedas,
                                               size_t *monto_cubierto, BigIntArray *solucion)
{
    size_t amount;
    size_t stride;
    size_t estados;
    size_t *valores = NULL;
    size_t *cantidades = NULL;
    unsigned char *alcanzable = NULL;
    size_t *prev_monto = NULL;
    size_t *moneda = NULL;
    size_t min_valor = (size_t)-1;
    size_t i;
    size_t k;
    size_t objetivo_k = (size_t)-1;
    size_t objetivo_monto = (size_t)-1;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount))
        return DP_NO_APLICA;

    /* if: comprueba monto_cubierto == NULL antes de ejecutar esta rama. */
    if (monto_cubierto == NULL)
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    /* if: comprueba valores == NULL || cantidades == NULL antes de ejecutar esta rama. */
    if (valores == NULL || cantidades == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]))
            goto cleanup;

        /* if: comprueba valores[i] > 0 && valores[i] < min_valor antes de ejecutar esta rama. */
        if (valores[i] > 0 && valores[i] < min_valor)
            min_valor = valores[i];
    }

    /* if: comprueba amount == 0 antes de ejecutar esta rama. */
    if (amount == 0)
    {
        /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
        if (min_monedas == 0)
        {
            *monto_cubierto = 0;
            resultado =
                cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;
        }
        else
        {
            resultado = DP_SIN_SOLUCION;
        }
        goto cleanup;
    }

    /* if: comprueba min_valor == (size_t)-1 antes de ejecutar esta rama. */
    if (min_valor == (size_t)-1)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t tope_natural = amount / min_valor;
        /* if: comprueba max_monedas > tope_natural antes de ejecutar esta rama. */
        if (max_monedas > tope_natural)
            max_monedas = tope_natural;
    }

    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /* if: comprueba max_monedas > ((size_t)-1) / (amount + 1) - 1 antes de ejecutar esta rama. */
    if (max_monedas > ((size_t)-1) / (amount + 1) - 1)
        goto cleanup;

    stride = amount + 1;
    estados = (max_monedas + 1) * stride;
    if (estados > SIZE_MAX / sizeof(size_t))
        goto cleanup;

    alcanzable = (unsigned char *)calloc(estados, sizeof(unsigned char));
    prev_monto = (size_t *)malloc(estados * sizeof(size_t));
    moneda = (size_t *)malloc(estados * sizeof(size_t));
    /* if: comprueba alcanzable == NULL || prev_monto == NULL || moneda == NULL antes de ejecutar esta rama. */
    if (alcanzable == NULL || prev_monto == NULL || moneda == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < estados; i++ para recorrer el bloque. */
    for (i = 0; i < estados; i++)
    {
        prev_monto[i] = 0;
        moneda[i] = denom->len;
    }

    alcanzable[0] = 1;
    /* for: itera segun k = 1; k <= max_monedas; k++ para recorrer el bloque. */
    for (k = 1; k <= max_monedas; k++)
    {
        size_t monto_k;

        /* for: itera segun monto_k = 0; monto_k <= amount; monto_k++ para recorrer el bloque. */
        for (monto_k = 0; monto_k <= amount; monto_k++)
        {
            size_t j;
            size_t idx = k * stride + monto_k;

            /* for: itera segun j = 0; j < denom->len; j++ para recorrer el bloque. */
            for (j = 0; j < denom->len; j++)
            {
                size_t valor = valores[j];
                size_t idx_prev;

                /* if: comprueba valor == 0 || valor > monto_k antes de ejecutar esta rama. */
                if (valor == 0 || valor > monto_k)
                    continue;

                idx_prev = (k - 1) * stride + (monto_k - valor);
                /* if: comprueba !alcanzable[idx_prev] antes de ejecutar esta rama. */
                if (!alcanzable[idx_prev])
                    continue;

                alcanzable[idx] = 1;
                prev_monto[idx] = monto_k - valor;
                moneda[idx] = j;
                break;
            }
        }
    }

    {
        size_t monto_busqueda = amount;
        int encontrado = 0;

        /* while: repite el bloque mientras se cumpla 1. */
        while (1)
        {
            /* for: itera segun k = min_monedas; k <= max_monedas; k++ para recorrer el bloque. */
            for (k = min_monedas; k <= max_monedas; k++)
            {
                /* if: comprueba alcanzable[k * stride + monto_busqueda] antes de ejecutar esta rama. */
                if (alcanzable[k * stride + monto_busqueda])
                {
                    objetivo_k = k;
                    objetivo_monto = monto_busqueda;
                    encontrado = 1;
                    break;
                }
            }

            /* if: comprueba encontrado antes de ejecutar esta rama. */
            if (encontrado)
                break;

            /* if: comprueba monto_busqueda == 0 antes de ejecutar esta rama. */
            if (monto_busqueda == 0)
                break;

            monto_busqueda--;
        }
    }

    /* if: comprueba objetivo_k == (size_t)-1 || objetivo_monto == (size_t)-1 || objetivo_... antes de ejecutar esta rama. */
    if (objetivo_k == (size_t)-1 || objetivo_monto == (size_t)-1 || objetivo_monto == 0)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t monto_actual = objetivo_monto;
        size_t k_actual = objetivo_k;

        /* while: repite el bloque mientras se cumpla k_actual > 0. */
        while (k_actual > 0)
        {
            size_t idx = k_actual * stride + monto_actual;
            size_t j = moneda[idx];

            /* if: comprueba j >= denom->len || prev_monto[idx] > monto_actual antes de ejecutar esta rama. */
            if (j >= denom->len || prev_monto[idx] > monto_actual)
                goto cleanup;

            cantidades[j]++;
            monto_actual = prev_monto[idx];
            k_actual--;
        }

        /* if: comprueba monto_actual != 0 antes de ejecutar esta rama. */
        if (monto_actual != 0)
            goto cleanup;
    }

    *monto_cubierto = objetivo_monto;
    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(cantidades);
    free(alcanzable);
    free(prev_monto);
    free(moneda);
    return resultado;
}

typedef struct
{
    size_t previous;
    size_t denomination;
    size_t quantity;
} DPMaxPieceNode;

#define DP_MAX_PIECE_NODES ((size_t)2000000)

/* Bounded-stock maximum-piece DP for a nearest request with a positive
 * minimum and no maximum. Binary grouping makes each stock chunk a 0/1
 * item; immutable predecessor nodes preserve the exact reconstruction.
 * The node cap is a hard memory bound, never a false "no solution" result:
 * resource exhaustion returns DP_NO_APLICA and the caller fails safely.
 */
static int calcular_dp_stock_cercano_minimo(const BigIntArray *denom, const BigIntArray *stock,
                                            size_t amount, size_t min_monedas,
                                            size_t *monto_cubierto, BigIntArray *solucion)
{
    size_t *valores = NULL, *topes = NULL, *max_piezas = NULL;
    size_t *plan_nodo = NULL, *cantidades = NULL;
    DPMaxPieceNode *nodos = NULL;
    size_t nodos_len = 0, nodos_cap = 0, i, objetivo = amount;
    int resultado = DP_NO_APLICA;
    if (!denom || !denom->items || !denom->len || !stock || !stock->items ||
        stock->len != denom->len || !monto_cubierto || !solucion || min_monedas == 0)
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    topes = (size_t *)calloc(denom->len, sizeof(size_t));
    max_piezas = (size_t *)malloc((amount + 1) * sizeof(size_t));
    plan_nodo = (size_t *)malloc((amount + 1) * sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    if (!valores || !topes || !max_piezas || !plan_nodo || !cantidades)
        goto cleanup;

    for (i = 0; i < denom->len; ++i)
    {
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) ||
            !bigint_a_size_con_tope(&stock->items[i], amount, &topes[i]) || valores[i] == 0)
            goto cleanup;
    }
    for (i = 0; i <= amount; ++i)
    {
        max_piezas[i] = SIZE_MAX;
        plan_nodo[i] = SIZE_MAX;
    }
    max_piezas[0] = 0;

    for (i = 0; i < denom->len; ++i)
    {
        size_t value = valores[i];
        size_t copies, chunk = 1;
        if (value > amount)
            continue;
        copies = topes[i];
        if (copies > amount / value)
            copies = amount / value;
        while (copies > 0)
        {
            size_t take = chunk < copies ? chunk : copies;
            size_t cost = take * value;
            copies -= take;
            for (size_t sum = amount; sum >= cost; --sum)
            {
                size_t previous = sum - cost;
                if (max_piezas[previous] != SIZE_MAX)
                {
                    size_t candidate = max_piezas[previous] + take;
                    if (max_piezas[sum] == SIZE_MAX || candidate > max_piezas[sum])
                    {
                        if (nodos_len >= DP_MAX_PIECE_NODES)
                            goto cleanup;
                        if (nodos_len == nodos_cap)
                        {
                            size_t next = nodos_cap ? nodos_cap * 2 : 1024;
                            if (next > DP_MAX_PIECE_NODES)
                                next = DP_MAX_PIECE_NODES;
                            if (next <= nodos_cap || next > SIZE_MAX / sizeof(DPMaxPieceNode))
                                goto cleanup;
                            DPMaxPieceNode *grown =
                                (DPMaxPieceNode *)realloc(nodos, next * sizeof(DPMaxPieceNode));
                            if (!grown)
                                goto cleanup;
                            nodos = grown;
                            nodos_cap = next;
                        }
                        nodos[nodos_len].previous = plan_nodo[previous];
                        nodos[nodos_len].denomination = i;
                        nodos[nodos_len].quantity = take;
                        plan_nodo[sum] = nodos_len++;
                        max_piezas[sum] = candidate;
                    }
                }
                if (sum == cost)
                    break;
            }
            if (chunk <= SIZE_MAX / 2)
                chunk *= 2;
            else
                chunk = copies;
        }
    }

    while (objetivo > 0 && (max_piezas[objetivo] == SIZE_MAX || max_piezas[objetivo] < min_monedas))
        --objetivo;
    if (objetivo == 0)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }
    for (size_t node = plan_nodo[objetivo]; node != SIZE_MAX; node = nodos[node].previous)
    {
        if (node >= nodos_len || nodos[node].denomination >= denom->len ||
            cantidades[nodos[node].denomination] > SIZE_MAX - nodos[node].quantity)
            goto cleanup;
        cantidades[nodos[node].denomination] += nodos[node].quantity;
    }
    if (!cargar_solucion_size(cantidades, denom->len, solucion))
        goto cleanup;
    *monto_cubierto = objetivo;
    resultado = DP_OK;

cleanup:
    free(valores);
    free(topes);
    free(max_piezas);
    free(plan_nodo);
    free(cantidades);
    free(nodos);
    return resultado;
}

/* funcion calcular_dp_stock_cercano_rango: contiene la logica principal de esta operacion. */
static int calcular_dp_stock_cercano_rango(const BigInt *monto, const BigIntArray *denom,
                                           const BigIntArray *stock, size_t min_monedas,
                                           size_t max_monedas, size_t *monto_cubierto,
                                           BigIntArray *solucion)
{
    size_t amount;
    size_t stride;
    size_t estados;
    size_t *valores = NULL;
    size_t *topes = NULL;
    size_t *cantidades = NULL;
    unsigned char *alcanzable = NULL;
    size_t *prev_k = NULL;
    size_t *prev_monto = NULL;
    size_t *item_usado = NULL;
    DPItemStock *items = NULL;
    size_t items_len = 0;
    size_t items_cap = 0;
    size_t i;
    size_t objetivo_k = (size_t)-1;
    size_t objetivo_monto = (size_t)-1;
    size_t tope_monedas = 0;
    const size_t invalid = (size_t)-1;
    int resultado = DP_NO_APLICA;

    /* if: comprueba !bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount) antes de ejecutar esta rama. */
    if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &amount))
        return DP_NO_APLICA;

    /* if: comprueba monto_cubierto == NULL antes de ejecutar esta rama. */
    if (monto_cubierto == NULL)
        return DP_NO_APLICA;

    valores = (size_t *)calloc(denom->len, sizeof(size_t));
    topes = (size_t *)calloc(denom->len, sizeof(size_t));
    cantidades = (size_t *)calloc(denom->len, sizeof(size_t));
    /* if: comprueba valores == NULL || topes == NULL || cantidades == NULL antes de ejecutar esta rama. */
    if (valores == NULL || topes == NULL || cantidades == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        size_t cap_uso;

        /* if: comprueba !bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) || antes de ejecutar esta rama. */
        if (!bigint_a_size_con_tope(&denom->items[i], amount + 1, &valores[i]) ||
            !bigint_a_size_con_tope(&stock->items[i], amount, &topes[i]))
        {
            goto cleanup;
        }

        /* if: comprueba valores[i] == 0 antes de ejecutar esta rama. */
        if (valores[i] == 0)
            continue;

        cap_uso = topes[i];
        {
            size_t cap_por_monto = amount / valores[i];
            /* if: comprueba cap_por_monto < cap_uso antes de ejecutar esta rama. */
            if (cap_por_monto < cap_uso)
                cap_uso = cap_por_monto;
        }

        tope_monedas += cap_uso;
    }

    /* if: comprueba amount == 0 antes de ejecutar esta rama. */
    if (amount == 0)
    {
        /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
        if (min_monedas == 0)
        {
            *monto_cubierto = 0;
            resultado =
                cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;
        }
        else
        {
            resultado = DP_SIN_SOLUCION;
        }
        goto cleanup;
    }

    /* if: comprueba max_monedas > tope_monedas antes de ejecutar esta rama. */
    if (max_monedas > tope_monedas)
        max_monedas = tope_monedas;

    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    /* for: itera segun i = 0; i < denom->len; i++ para recorrer el bloque. */
    for (i = 0; i < denom->len; i++)
    {
        size_t cap_uso;
        size_t chunk = 1;

        /* if: comprueba valores[i] == 0 antes de ejecutar esta rama. */
        if (valores[i] == 0)
            continue;

        cap_uso = topes[i];
        {
            size_t cap_por_monto = amount / valores[i];
            /* if: comprueba cap_por_monto < cap_uso antes de ejecutar esta rama. */
            if (cap_por_monto < cap_uso)
                cap_uso = cap_por_monto;
        }
        /* if: comprueba cap_uso > max_monedas antes de ejecutar esta rama. */
        if (cap_uso > max_monedas)
            cap_uso = max_monedas;

        /* while: repite el bloque mientras se cumpla cap_uso > 0. */
        while (cap_uso > 0)
        {
            size_t take = (chunk < cap_uso) ? chunk : cap_uso;
            size_t valor_item = take * valores[i];

            /* if: comprueba !push_item_stock(&items, &items_len, &items_cap, i, take, valor_item) antes de ejecutar esta rama. */
            if (!push_item_stock(&items, &items_len, &items_cap, i, take, valor_item))
                goto cleanup;

            cap_uso -= take;
            /* if: comprueba chunk <= ((size_t)-1) / 2 antes de ejecutar esta rama. */
            if (chunk <= ((size_t)-1) / 2)
                chunk *= 2;
            else
                chunk = cap_uso;
        }
    }

    /* if: comprueba max_monedas > ((size_t)-1) / (amount + 1) - 1 antes de ejecutar esta rama. */
    if (max_monedas > ((size_t)-1) / (amount + 1) - 1)
        goto cleanup;

    stride = amount + 1;
    estados = (max_monedas + 1) * stride;
    if (estados > SIZE_MAX / sizeof(size_t))
        goto cleanup;

    alcanzable = (unsigned char *)calloc(estados, sizeof(unsigned char));
    prev_k = (size_t *)malloc(estados * sizeof(size_t));
    prev_monto = (size_t *)malloc(estados * sizeof(size_t));
    item_usado = (size_t *)malloc(estados * sizeof(size_t));
    /* if: comprueba alcanzable == NULL || prev_k == NULL || prev_monto == NULL || item_us... antes de ejecutar esta rama. */
    if (alcanzable == NULL || prev_k == NULL || prev_monto == NULL || item_usado == NULL)
        goto cleanup;

    /* for: itera segun i = 0; i < estados; i++ para recorrer el bloque. */
    for (i = 0; i < estados; i++)
    {
        prev_k[i] = invalid;
        prev_monto[i] = 0;
        item_usado[i] = invalid;
    }

    alcanzable[0] = 1;
    /* for: itera segun i = 0; i < items_len; i++ para recorrer el bloque. */
    for (i = 0; i < items_len; i++)
    {
        size_t k;
        size_t valor_item = items[i].valor;
        size_t monedas_item = items[i].monedas;

        /* for: itera segun k = max_monedas + 1; k > monedas_item; para recorrer el bloque. */
        for (k = max_monedas + 1; k > monedas_item;)
        {
            size_t kk = k - 1;
            size_t m;

            /* for: itera segun m = amount + 1; m > valor_item; para recorrer el bloque. */
            for (m = amount + 1; m > valor_item;)
            {
                size_t mm = m - 1;
                size_t idx = kk * stride + mm;
                size_t idx_prev = (kk - monedas_item) * stride + (mm - valor_item);

                /* if: comprueba !alcanzable[idx] && alcanzable[idx_prev] antes de ejecutar esta rama. */
                if (!alcanzable[idx] && alcanzable[idx_prev])
                {
                    alcanzable[idx] = 1;
                    prev_k[idx] = kk - monedas_item;
                    prev_monto[idx] = mm - valor_item;
                    item_usado[idx] = i;
                }

                m--;
            }

            k--;
        }
    }

    {
        size_t monto_busqueda = amount;
        int encontrado = 0;

        /* while: repite el bloque mientras se cumpla 1. */
        while (1)
        {
            /* for: itera segun i = min_monedas; i <= max_monedas; i++ para recorrer el bloque. */
            for (i = min_monedas; i <= max_monedas; i++)
            {
                /* if: comprueba alcanzable[i * stride + monto_busqueda] antes de ejecutar esta rama. */
                if (alcanzable[i * stride + monto_busqueda])
                {
                    objetivo_k = i;
                    objetivo_monto = monto_busqueda;
                    encontrado = 1;
                    break;
                }
            }

            /* if: comprueba encontrado antes de ejecutar esta rama. */
            if (encontrado)
                break;

            /* if: comprueba monto_busqueda == 0 antes de ejecutar esta rama. */
            if (monto_busqueda == 0)
                break;

            monto_busqueda--;
        }
    }

    /* if: comprueba objetivo_k == (size_t)-1 || objetivo_monto == (size_t)-1 || objetivo_... antes de ejecutar esta rama. */
    if (objetivo_k == (size_t)-1 || objetivo_monto == (size_t)-1 || objetivo_monto == 0)
    {
        resultado = DP_SIN_SOLUCION;
        goto cleanup;
    }

    {
        size_t k_actual = objetivo_k;
        size_t monto_actual = objetivo_monto;

        /* while: repite el bloque mientras se cumpla k_actual > 0. */
        while (k_actual > 0)
        {
            size_t idx = k_actual * stride + monto_actual;
            size_t idx_item = item_usado[idx];

            /* if: comprueba idx_item == invalid || idx_item >= items_len antes de ejecutar esta rama. */
            if (idx_item == invalid || idx_item >= items_len)
                goto cleanup;

            cantidades[items[idx_item].idx_denom] += items[idx_item].monedas;
            monto_actual = prev_monto[idx];
            k_actual = prev_k[idx];
        }

        /* if: comprueba monto_actual != 0 antes de ejecutar esta rama. */
        if (monto_actual != 0)
            goto cleanup;
    }

    *monto_cubierto = objetivo_monto;
    resultado = cargar_solucion_size(cantidades, denom->len, solucion) ? DP_OK : DP_NO_APLICA;

cleanup:
    free(valores);
    free(topes);
    free(cantidades);
    free(alcanzable);
    free(prev_k);
    free(prev_monto);
    free(item_usado);
    free(items);
    return resultado;
}

/* funcion solucion_cumple_max_monedas: contiene la logica principal de esta operacion. */
static int solucion_cumple_max_monedas(const BigIntArray *solucion, size_t max_monedas)
{
    size_t total = 0;
    size_t i;

    /* if: comprueba solucion == NULL || solucion->items == NULL antes de ejecutar esta rama. */
    if (solucion == NULL || solucion->items == NULL)
        return 0;

    /* for: itera segun i = 0; i < solucion->len; i++ para recorrer el bloque. */
    for (i = 0; i < solucion->len; i++)
    {
        size_t valor;

        /* if: comprueba !bigint_a_size_limitado(&solucion->items[i], max_monedas - total, &va... antes de ejecutar esta rama. */
        if (!bigint_a_size_limitado(&solucion->items[i], max_monedas - total, &valor))
            return 0;

        total += valor;
    }

    return total <= max_monedas;
}

/* funcion copiar_bigint: contiene la logica principal de esta operacion. */
static int copiar_bigint(BigInt *dest, const BigInt *src)
{
    /* if: comprueba dest == NULL || src == NULL || src->digits == NULL antes de ejecutar esta rama. */
    if (dest == NULL || src == NULL || src->digits == NULL)
        return 0;

    /* if: comprueba bigint_set(dest, src) antes de ejecutar esta rama. */
    if (bigint_set(dest, src))
        return 1;

    return bigint_init(dest, src->digits);
}

/*
 * For y small coins in a fixed residue class, the largest-coin count x
 * can be decreased by b/g while y grows by a/g, without changing
 * the covered amount. Each step increases the piece count by (a-b)/g.
 * Determine the minimum number of such steps needed to satisfy a
 * lower piece-count bound; all arithmetic that may exceed size_t is BigInt.
 * Returns 1 when feasible, 0 when impossible in this class, -1 on error.
 */
static int pasos_residuo_minimo(const BigInt *quotient, size_t high_loss, size_t y, size_t minimum,
                                size_t high_step, size_t delta, size_t *out_steps)
{
    BigInt loss = {0}, x = {0}, small = {0}, total = {0}, bound = {0};
    BigInt deficit = {0}, steps_big = {0}, step_big = {0}, needed = {0};
    size_t missing = 0, steps = 0;
    int rc = -1;
    if (!out_steps || !delta || !quotient || !quotient->digits)
        return -1;
    if (minimum == 0)
    {
        *out_steps = 0;
        return 1;
    }
    if (!size_a_bigint(high_loss, &loss) || !bigint_subtract(quotient, &loss, &x) ||
        !size_a_bigint(y, &small) || !bigint_add(&x, &small, &total) ||
        !size_a_bigint(minimum, &bound))
        goto end;
    if (bigint_compare(&total, &bound) >= 0)
    {
        *out_steps = 0;
        rc = 1;
        goto end;
    }
    if (!bigint_subtract(&bound, &total, &deficit) ||
        !bigint_a_size_limitado(&deficit, minimum, &missing) || missing == 0)
        goto end;
    steps = 1 + (missing - 1) / delta;
    if (!size_a_bigint(steps, &steps_big) || !size_a_bigint(high_step, &step_big) ||
        !bigint_multiply(&steps_big, &step_big, &needed))
        goto end;
    if (bigint_compare(&x, &needed) < 0)
    {
        rc = 0;
        goto end;
    }
    *out_steps = steps;
    rc = 1;
end:
    bigint_free(&loss);
    bigint_free(&x);
    bigint_free(&small);
    bigint_free(&total);
    bigint_free(&bound);
    bigint_free(&deficit);
    bigint_free(&steps_big);
    bigint_free(&step_big);
    bigint_free(&needed);
    return rc;
}

/*
 * Closest amount with two unlimited positive denominations <=50,000.
 * Let a>b and g=gcd(a,b). Every minimum-piece representation can use
 * fewer than a/g coins of value b: a/g small coins can always be replaced
 * with b/g large coins of equal value and strictly fewer total pieces.
 * For each such count y, take x=floor((amount-b*y)/a). The residual amount
 * is <a and can be compared using size_t without truncating BigInt.
 * Thus at most 50,000 integer iterations and a handful of BigInt operations
 * prove both maximum reachable coverage and minimum piece count.
 * Return -1 when outside this proven special case, 0 on runtime failure.
 */
static int cercano_dos_denominaciones_bigint(const BigInt *monto, const BigIntArray *denom,
                                             size_t min_monedas, BigInt *monto_cubierto,
                                             BigIntArray *solucion)
{
    size_t d[2], high, low, a, b, g, max_y, cap, clipped = 0;
    size_t remaining_mod = 0, best_rem = SIZE_MAX, best_y = 0, best_steps = 0;
    BigInt large = {0}, big_q = {0}, big_r = {0};
    BigInt paid = {0}, left = {0}, high_count = {0}, residual = {0};
    BigInt partial = {0}, low_count = {0};
    int outcome = 0;
    if (!monto || !monto->digits || !denom || !denom->items || denom->len != 2 || !monto_cubierto ||
        !solucion)
        return -1;
    if (!bigint_a_size_limitado(&denom->items[0], 50000, &d[0]) ||
        !bigint_a_size_limitado(&denom->items[1], 50000, &d[1]) || d[0] == 0 || d[1] == 0 ||
        d[0] == d[1])
        return -1;

    high = d[0] > d[1] ? 0 : 1;
    low = 1 - high;
    a = d[high];
    b = d[low];
    g = a;
    {
        size_t t = b;
        while (t != 0)
        {
            size_t r = g % t;
            g = t;
            t = r;
        }
    }
    max_y = a / g;
    if (b != 0 && max_y - 1 > SIZE_MAX / b)
        return -1;
    cap = (max_y - 1) * b;
    if (!bigint_a_size_con_tope(monto, cap, &clipped) || !size_a_bigint(a, &large) ||
        !bigint_divmod(monto, &large, &big_q, &big_r) ||
        !bigint_a_size_limitado(&big_r, a - 1, &remaining_mod))
        goto cleanup;

    for (size_t y = 0; y < max_y; ++y)
    {
        size_t y_value = y * b;
        if (y_value > clipped)
            break;
        size_t rem = (remaining_mod + a - (y_value % a)) % a;
        if (rem < best_rem)
        {
            size_t steps = 0;
            size_t high_loss = y_value / a + (y_value % a > remaining_mod ? 1 : 0);
            int feasible =
                pasos_residuo_minimo(&big_q, high_loss, y, min_monedas, b / g, (a - b) / g, &steps);
            if (feasible < 0)
                goto cleanup;
            if (feasible == 1)
            {
                best_rem = rem;
                best_y = y;
                best_steps = steps;
            }
        }
    }
    if (best_rem == SIZE_MAX)
        goto cleanup;
    if (!size_a_bigint(best_y * b, &paid) || !bigint_subtract(monto, &paid, &left) ||
        !bigint_divmod(&left, &large, &high_count, &residual) ||
        !bigint_subtract(monto, &residual, &partial) || !size_a_bigint(best_y, &low_count))
        goto cleanup;
    if (bigint_is_zero(&partial))
        goto cleanup;
    if (best_steps)
    {
        BigInt steps = {0}, hi_unit = {0}, lo_unit = {0};
        BigInt hi_take = {0}, lo_add = {0}, adjusted_hi = {0}, adjusted_lo = {0};
        int adjusted =
            size_a_bigint(best_steps, &steps) && size_a_bigint(b / g, &hi_unit) &&
            size_a_bigint(a / g, &lo_unit) && bigint_multiply(&steps, &hi_unit, &hi_take) &&
            bigint_multiply(&steps, &lo_unit, &lo_add) &&
            bigint_subtract(&high_count, &hi_take, &adjusted_hi) &&
            bigint_add(&low_count, &lo_add, &adjusted_lo) &&
            bigint_set(&high_count, &adjusted_hi) && bigint_set(&low_count, &adjusted_lo);
        bigint_free(&steps);
        bigint_free(&hi_unit);
        bigint_free(&lo_unit);
        bigint_free(&hi_take);
        bigint_free(&lo_add);
        bigint_free(&adjusted_hi);
        bigint_free(&adjusted_lo);
        if (!adjusted)
            goto cleanup;
    }

    if (!bigint_array_create(solucion, 2))
        goto cleanup;
    if (!bigint_array_set(solucion, high, &high_count) ||
        !bigint_array_set(solucion, low, &low_count) || !copiar_bigint(monto_cubierto, &partial))
    {
        bigint_array_free(solucion);
        goto cleanup;
    }
    outcome = 1;

cleanup:
    bigint_free(&large);
    bigint_free(&big_q);
    bigint_free(&big_r);
    bigint_free(&paid);
    bigint_free(&left);
    bigint_free(&high_count);
    bigint_free(&residual);
    bigint_free(&partial);
    bigint_free(&low_count);
    return outcome;
}

/*
 * Exact nearest change for TWO bounded denominations when the amount and
 * relevant stock quantities fit size_t. Intended for the large-amount path
 * above 50,000. For y small coins modulo a/gcd(a,b), coverage increases
 * until the high-coin stock stops binding, then coverage is constant and the
 * earliest y gives the fewest coins. Two candidates per residue suffice.
 */
typedef struct
{
    size_t amount, a, b, high_stock;
    size_t covered, high_count, low_count, pieces;
    int found;
} NearStockTwo;

static void consider_nearest_stock_two(NearStockTwo *state, size_t y)
{
    size_t small_value = y * state->b;
    size_t x = (state->amount - small_value) / state->a;
    if (x > state->high_stock)
        x = state->high_stock;
    size_t paid = x * state->a + small_value;
    size_t pieces = x + y;
    if (paid == 0)
        return;
    if (!state->found || paid > state->covered ||
        (paid == state->covered && pieces < state->pieces))
    {
        state->found = 1;
        state->covered = paid;
        state->high_count = x;
        state->low_count = y;
        state->pieces = pieces;
    }
}

static int cercano_dos_denominaciones_stock_size(const BigInt *monto, const BigIntArray *denom,
                                                 const BigIntArray *stock, BigInt *monto_cubierto,
                                                 BigIntArray *solucion)
{
    size_t amount = 0, d[2] = {0}, high = 0, low = 1;
    size_t high_stock = 0, max_y = 0, gcd, period, saturated;
    BigInt hi = {0}, lo = {0};
    int result = 0;

    if (!monto || !denom || !denom->items || denom->len != 2 || !stock || !stock->items ||
        stock->len != 2 || !monto_cubierto || !solucion ||
        !bigint_a_size_limitado(monto, SIZE_MAX, &amount) ||
        !bigint_a_size_limitado(&denom->items[0], 50000, &d[0]) ||
        !bigint_a_size_limitado(&denom->items[1], 50000, &d[1]) || !d[0] || !d[1] || d[0] == d[1])
        return -1;

    if (d[1] > d[0])
    {
        high = 1;
        low = 0;
    }
    size_t a = d[high], b = d[low];
    if (!bigint_a_size_con_tope(&stock->items[high], amount / a, &high_stock) ||
        !bigint_a_size_con_tope(&stock->items[low], amount / b, &max_y))
        return 0;
    gcd = a;
    {
        size_t x = b;
        while (x)
        {
            size_t rem = gcd % x;
            gcd = x;
            x = rem;
        }
    }
    period = a / gcd;
    saturated = (amount - high_stock * a) / b;
    NearStockTwo best = {.amount = amount, .a = a, .b = b, .high_stock = high_stock};

    for (size_t r = 0; r < period && r <= max_y; ++r)
    {
        size_t top = saturated < max_y ? saturated : max_y;
        if (top >= r)
        {
            size_t y = r + ((top - r) / period) * period;
            consider_nearest_stock_two(&best, y);
        }
        if (saturated < r)
        {
            consider_nearest_stock_two(&best, r);
        }
        else if (saturated < max_y)
        {
            size_t steps = (saturated - r) / period;
            /* Bound the addition by max_y to prevent size_t overflow. */
            if (steps < (max_y - r) / period)
                consider_nearest_stock_two(&best, r + (steps + 1) * period);
        }
    }

    if (!best.found)
        return 0;
    if (!size_a_bigint(best.high_count, &hi) || !size_a_bigint(best.low_count, &lo) ||
        !bigint_array_create(solucion, 2))
        goto cleanup;
    if (!bigint_array_set(solucion, high, &hi) || !bigint_array_set(solucion, low, &lo) ||
        !size_a_bigint(best.covered, monto_cubierto))
    {
        bigint_array_free(solucion);
        goto cleanup;
    }
    result = 1;
cleanup:
    bigint_free(&hi);
    bigint_free(&lo);
    return result;
}

/* funcion construir_sufijos_stock: contiene la logica principal de esta operacion. */
static int construir_sufijos_stock(const BigIntArray *denom, const BigIntArray *stock,
                                   BigInt **sufijos_out)
{
    BigInt *sufijos;
    size_t i;

    /* if: comprueba denom == NULL || stock == NULL || sufijos_out == NULL || denom->len !... antes de ejecutar esta rama. */
    if (denom == NULL || stock == NULL || sufijos_out == NULL || denom->len != stock->len)
        return 0;

    sufijos = (BigInt *)calloc(denom->len + 1, sizeof(BigInt));
    /* if: comprueba sufijos == NULL antes de ejecutar esta rama. */
    if (sufijos == NULL)
        return 0;

    /* if: comprueba !bigint_init(&sufijos[denom->len], "0") antes de ejecutar esta rama. */
    if (!bigint_init(&sufijos[denom->len], "0"))
    {
        free(sufijos);
        return 0;
    }

    /* for: itera segun i = denom->len; i > 0; i-- para recorrer el bloque. */
    for (i = denom->len; i > 0; i--)
    {
        BigInt aporte = {0};
        BigInt acumulado = {0};

        /* if: comprueba !bigint_multiply(&denom->items[i - 1], &stock->items[i - 1], &aporte) || antes de ejecutar esta rama. */
        if (!bigint_multiply(&denom->items[i - 1], &stock->items[i - 1], &aporte) ||
            !bigint_add(&aporte, &sufijos[i], &acumulado) ||
            !copiar_bigint(&sufijos[i - 1], &acumulado))
        {
            size_t j;
            bigint_free(&aporte);
            bigint_free(&acumulado);
            /* for: itera segun j = 0; j <= denom->len; j++ para recorrer el bloque. */
            for (j = 0; j <= denom->len; j++)
                bigint_free(&sufijos[j]);
            free(sufijos);
            return 0;
        }

        bigint_free(&aporte);
        bigint_free(&acumulado);
    }

    *sufijos_out = sufijos;
    return 1;
}

/* funcion liberar_sufijos_stock: contiene la logica principal de esta operacion. */
static void liberar_sufijos_stock(BigInt *sufijos, size_t len)
{
    size_t i;

    /* if: comprueba sufijos == NULL antes de ejecutar esta rama. */
    if (sufijos == NULL)
        return;

    /* for: itera segun i = 0; i <= len; i++ para recorrer el bloque. */
    for (i = 0; i <= len; i++)
        bigint_free(&sufijos[i]);
    free(sufijos);
}

/* funcion backtrack_ilimitado: contiene la logica principal de esta operacion. */
static int backtrack_ilimitado(const BigIntArray *denom, const BigInt *one, const BigInt *zero,
                               BigInt *restante, BigIntArray *solucion, size_t index)
{
    BigInt max_usable = {0};
    BigInt residuo = {0};
    BigInt cuenta = {0};
    BigInt uso = {0};
    BigInt actual_restante = {0};
    int ok = 0;

    /* if: comprueba bigint_is_zero(restante) antes de ejecutar esta rama. */
    if (bigint_is_zero(restante))
        return 1;
    /* if: comprueba index >= denom->len antes de ejecutar esta rama. */
    if (index >= denom->len)
        return 0;

    /* if: comprueba bigint_is_zero(&denom->items[index]) antes de ejecutar esta rama. */
    if (bigint_is_zero(&denom->items[index]))
    {
        /* if: comprueba !bigint_array_set(solucion, index, zero) antes de ejecutar esta rama. */
        if (!bigint_array_set(solucion, index, zero))
            return 0;
        return backtrack_ilimitado(denom, one, zero, restante, solucion, index + 1);
    }

    /* if: comprueba !bigint_divmod(restante, &denom->items[index], &max_usable, &residuo) || antes de ejecutar esta rama. */
    if (!bigint_divmod(restante, &denom->items[index], &max_usable, &residuo) ||
        !copiar_bigint(&cuenta, &max_usable) ||
        !bigint_multiply(&denom->items[index], &cuenta, &uso) ||
        !bigint_subtract(restante, &uso, &actual_restante))
        goto cleanup;

    /* while: repite el bloque mientras se cumpla 1. */
    while (1)
    {
        /* if: comprueba !bigint_array_set(solucion, index, &cuenta) antes de ejecutar esta rama. */
        if (!bigint_array_set(solucion, index, &cuenta))
            goto cleanup;

        /* if: comprueba backtrack_ilimitado(denom, one, zero, &actual_restante, solucion, ind... antes de ejecutar esta rama. */
        if (backtrack_ilimitado(denom, one, zero, &actual_restante, solucion, index + 1))
        {
            ok = 1;
            goto cleanup;
        }

        /* if: comprueba bigint_compare(&cuenta, zero) == 0 antes de ejecutar esta rama. */
        if (bigint_compare(&cuenta, zero) == 0)
            break;

        {
            BigInt sig_cuenta = {0};
            BigInt sig_restante = {0};

            /* if: comprueba !bigint_subtract(&cuenta, one, &sig_cuenta) || antes de ejecutar esta rama. */
            if (!bigint_subtract(&cuenta, one, &sig_cuenta) ||
                !bigint_add(&actual_restante, &denom->items[index], &sig_restante))
            {
                bigint_free(&sig_cuenta);
                bigint_free(&sig_restante);
                goto cleanup;
            }

            bigint_free(&cuenta);
            bigint_free(&actual_restante);
            cuenta = sig_cuenta;
            actual_restante = sig_restante;
        }
    }

    /* if: comprueba !bigint_array_set(solucion, index, zero) antes de ejecutar esta rama. */
    if (!bigint_array_set(solucion, index, zero))
        goto cleanup;

cleanup:
    bigint_free(&max_usable);
    bigint_free(&residuo);
    bigint_free(&cuenta);
    bigint_free(&uso);
    bigint_free(&actual_restante);
    return ok;
}

/* funcion backtrack_stock: contiene la logica principal de esta operacion. */
static int backtrack_stock(const BigIntArray *denom, const BigIntArray *stock,
                           const BigIntArray *sufijos, const BigInt *one, const BigInt *zero,
                           BigInt *restante, BigIntArray *solucion, size_t index)
{
    BigInt max_usable = {0};
    BigInt residuo = {0};
    BigInt cuenta = {0};
    BigInt uso = {0};
    BigInt actual_restante = {0};
    int ok = 0;

    /* if: comprueba bigint_is_zero(restante) antes de ejecutar esta rama. */
    if (bigint_is_zero(restante))
        return 1;
    /* if: comprueba index >= denom->len antes de ejecutar esta rama. */
    if (index >= denom->len)
        return 0;
    /* if: comprueba sufijos != NULL && index < sufijos->len && bigint_compare(restante, &... antes de ejecutar esta rama. */
    if (sufijos != NULL && index < sufijos->len &&
        bigint_compare(restante, &sufijos->items[index]) > 0)
        return 0;

    /* if: comprueba bigint_is_zero(&denom->items[index]) antes de ejecutar esta rama. */
    if (bigint_is_zero(&denom->items[index]))
    {
        /* if: comprueba !bigint_array_set(solucion, index, zero) antes de ejecutar esta rama. */
        if (!bigint_array_set(solucion, index, zero))
            return 0;
        return backtrack_stock(denom, stock, sufijos, one, zero, restante, solucion, index + 1);
    }

    /* if: comprueba !bigint_divmod(restante, &denom->items[index], &max_usable, &residuo) antes de ejecutar esta rama. */
    if (!bigint_divmod(restante, &denom->items[index], &max_usable, &residuo))
        goto cleanup;

    /* if: comprueba bigint_compare(&max_usable, &stock->items[index]) > 0 antes de ejecutar esta rama. */
    if (bigint_compare(&max_usable, &stock->items[index]) > 0)
    {
        /* if: comprueba !copiar_bigint(&cuenta, &stock->items[index]) antes de ejecutar esta rama. */
        if (!copiar_bigint(&cuenta, &stock->items[index]))
            goto cleanup;
    }
    else
    {
        /* if: comprueba !copiar_bigint(&cuenta, &max_usable) antes de ejecutar esta rama. */
        if (!copiar_bigint(&cuenta, &max_usable))
            goto cleanup;
    }

    /* if: comprueba !bigint_multiply(&denom->items[index], &cuenta, &uso) || antes de ejecutar esta rama. */
    if (!bigint_multiply(&denom->items[index], &cuenta, &uso) ||
        !bigint_subtract(restante, &uso, &actual_restante))
        goto cleanup;

    /* while: repite el bloque mientras se cumpla 1. */
    while (1)
    {
        /* if: comprueba !bigint_array_set(solucion, index, &cuenta) antes de ejecutar esta rama. */
        if (!bigint_array_set(solucion, index, &cuenta))
            goto cleanup;

        /* if: comprueba backtrack_stock(denom, stock, sufijos, one, zero, &actual_restante, s... antes de ejecutar esta rama. */
        if (backtrack_stock(denom, stock, sufijos, one, zero, &actual_restante, solucion,
                            index + 1))
        {
            ok = 1;
            goto cleanup;
        }

        /* if: comprueba bigint_compare(&cuenta, zero) == 0 antes de ejecutar esta rama. */
        if (bigint_compare(&cuenta, zero) == 0)
            break;

        {
            BigInt sig_cuenta = {0};
            BigInt sig_restante = {0};

            /* if: comprueba !bigint_subtract(&cuenta, one, &sig_cuenta) || antes de ejecutar esta rama. */
            if (!bigint_subtract(&cuenta, one, &sig_cuenta) ||
                !bigint_add(&actual_restante, &denom->items[index], &sig_restante))
            {
                bigint_free(&sig_cuenta);
                bigint_free(&sig_restante);
                goto cleanup;
            }

            bigint_free(&cuenta);
            bigint_free(&actual_restante);
            cuenta = sig_cuenta;
            actual_restante = sig_restante;
        }
    }

    /* if: comprueba !bigint_array_set(solucion, index, zero) antes de ejecutar esta rama. */
    if (!bigint_array_set(solucion, index, zero))
        goto cleanup;

cleanup:
    bigint_free(&max_usable);
    bigint_free(&residuo);
    bigint_free(&cuenta);
    bigint_free(&uso);
    bigint_free(&actual_restante);
    return ok;
}

/*
 * Certifies optimal BigInt change up to 8 pieces for <=8 types
 * (up to four for larger alphabets). Tries counts in ascending order and enumerates
 * nondecreasing denomination indices. This never scales memory with amount.
 * A missing witness is inconclusive, not proof of infeasibility.
 */
static int testigo_corto_rec(const BigInt *remaining, const BigIntArray *denom,
                             const BigIntArray *stock, size_t start, size_t depth, size_t *counts)
{
    size_t i;
    if (depth == 0)
        return bigint_is_zero(remaining) ? 1 : 0;
    if (bigint_is_zero(remaining))
        return 0;
    for (i = start; i < denom->len; ++i)
    {
        BigInt next = {0};
        size_t limit = 0;
        int rc;
        if (!denom->items[i].digits || bigint_is_zero(&denom->items[i]) ||
            bigint_compare(&denom->items[i], remaining) > 0)
            continue;
        if (stock)
        {
            if (!bigint_a_size_con_tope(&stock->items[i], 20, &limit))
                return -1;
            if (counts[i] >= limit)
                continue;
        }
        if (!bigint_subtract(remaining, &denom->items[i], &next))
        {
            bigint_free(&next);
            return -1;
        }
        counts[i]++;
        rc = testigo_corto_rec(&next, denom, stock, i, depth - 1, counts);
        /* Keep the successful path for result reconstruction. */
        if (rc != 1)
            counts[i]--;
        bigint_free(&next);
        if (rc != 0)
            return rc;
    }
    return 0;
}

static int testigo_corto_bigint(const BigInt *amount, const BigIntArray *denom,
                                const BigIntArray *stock, size_t min, size_t max, BigIntArray *out)
{
    size_t counts[24] = {0}, depth, i;
    int rc = 0;
    if (!amount || !amount->digits || !denom || !denom->items || !out || !denom->len ||
        denom->len > 24 || min > max ||
        min > (denom->len <= 4   ? 20
               : denom->len <= 5 ? 12
               : denom->len <= 8 ? 8
                                 : 4) ||
        (stock && (!stock->items || stock->len != denom->len)))
        return 0;
    if (min < 1)
        min = 1;
    if (max > (denom->len <= 4 ? 20 : denom->len <= 5 ? 12 : denom->len <= 8 ? 8 : 4))
        max = (denom->len <= 4 ? 20 : denom->len <= 5 ? 12 : denom->len <= 8 ? 8 : 4);

    /* Rigorous early cutoff: even 'max' copies of the largest coin
       cannot cover the amount. Avoid exploring thousands of BigInt
       branches for astronomically large, unattainable targets. */
    {
        const BigInt *largest = &denom->items[0];
        BigInt copies = {0}, max_possible = {0};
        int ok, too_large;
        for (i = 0; i < denom->len; ++i)
        {
            if (!denom->items[i].digits)
                return -1;
            if (bigint_compare(&denom->items[i], largest) > 0)
                largest = &denom->items[i];
        }
        ok = size_a_bigint(max, &copies) && bigint_multiply(largest, &copies, &max_possible);
        too_large = ok && bigint_compare(amount, &max_possible) > 0;
        bigint_free(&copies);
        bigint_free(&max_possible);
        if (!ok)
            return -1;
        if (too_large)
            return 0;
    }
    for (depth = min; depth <= max; ++depth)
    {
        rc = testigo_corto_rec(amount, denom, stock, 0, depth, counts);
        if (rc != 0)
            break;
    }
    if (rc != 1)
        return rc;
    if (!bigint_array_create(out, denom->len))
        return -1;
    for (i = 0; i < denom->len; ++i)
    {
        BigInt qty = {0};
        int ok = size_a_bigint(counts[i], &qty) && bigint_array_set(out, i, &qty);
        bigint_free(&qty);
        if (!ok)
        {
            bigint_array_free(out);
            return -1;
        }
    }
    return 1;
}

/* funcion calcular_cambio_optimo: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo(const BigInt *monto, const BigIntArray *denominaciones,
                           BigIntArray *solucion)
{
    BigInt restante = {0};
    BigInt one = {0};
    BigInt zero = {0};
    int dp;
    int res;

    /* if: comprueba monto == NULL || denominaciones == NULL || solucion == NULL antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || solucion == NULL)
        return 0;

    dp = calcular_dp_ilimitado(monto, denominaciones, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
        return dp == DP_OK;

    if (testigo_corto_bigint(monto, denominaciones, NULL, 0, 4, solucion) == 1)
        return 1;

    /* A 5..8 piece witness remains exact for at most eight types. */
    if (denominaciones->len <= 8 &&
        testigo_corto_bigint(monto, denominaciones, NULL, 5, 8, solucion) == 1)
        return 1;

    /* 9..12 coins: only a small denomination alphabet is affordable. */
    if (denominaciones->len <= 5 &&
        testigo_corto_bigint(monto, denominaciones, NULL, 9, 12, solucion) == 1)
        return 1;

    /* Check 13..20 pieces only for at most four denominations. */
    if (denominaciones->len <= 4 &&
        testigo_corto_bigint(monto, denominaciones, NULL, 13, 20, solucion) == 1)
        return 1;

    /* if: comprueba !bigint_array_create(solucion, denominaciones->len) antes de ejecutar esta rama. */
    if (!bigint_array_create(solucion, denominaciones->len))
        return 0;
    /* if: comprueba !copiar_bigint(&restante, monto) || antes de ejecutar esta rama. */
    if (!copiar_bigint(&restante, monto) || !bigint_init(&one, "1") || !bigint_init(&zero, "0"))
    {
        bigint_free(&restante);
        bigint_free(&one);
        bigint_free(&zero);
        bigint_array_free(solucion);
        return 0;
    }

    res = backtrack_ilimitado(denominaciones, &one, &zero, &restante, solucion, 0);

    bigint_free(&restante);
    bigint_free(&one);
    bigint_free(&zero);
    /* if: comprueba !res antes de ejecutar esta rama. */
    if (!res)
        bigint_array_free(solucion);
    return res;
}

/* funcion calcular_cambio_optimo_stock: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo_stock(const BigInt *monto, const BigIntArray *denominaciones,
                                 const BigIntArray *stock, BigIntArray *solucion)
{
    BigInt restante = {0};
    BigInt one = {0};
    BigInt zero = {0};
    BigInt *sufijos_raw = NULL;
    BigIntArray sufijos = {0};
    int dp;
    int res;

    /* if: comprueba monto == NULL || denominaciones == NULL || stock == NULL || solucion... antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || stock == NULL || solucion == NULL)
        return 0;
    /* if: comprueba denominaciones->len != stock->len antes de ejecutar esta rama. */
    if (denominaciones->len != stock->len)
        return 0;

    dp = calcular_dp_stock(monto, denominaciones, stock, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
        return dp == DP_OK;

    if (testigo_corto_bigint(monto, denominaciones, stock, 0, 4, solucion) == 1)
        return 1;

    /* A 5..8 piece witness remains exact for at most eight types. */
    if (denominaciones->len <= 8 &&
        testigo_corto_bigint(monto, denominaciones, stock, 5, 8, solucion) == 1)
        return 1;

    /* 9..12 coins: only a small denomination alphabet is affordable. */
    if (denominaciones->len <= 5 &&
        testigo_corto_bigint(monto, denominaciones, stock, 9, 12, solucion) == 1)
        return 1;

    /* Check 13..20 pieces only for at most four denominations. */
    if (denominaciones->len <= 4 &&
        testigo_corto_bigint(monto, denominaciones, stock, 13, 20, solucion) == 1)
        return 1;

    /* if: comprueba !bigint_array_create(solucion, denominaciones->len) antes de ejecutar esta rama. */
    if (!bigint_array_create(solucion, denominaciones->len))
        return 0;

    /* if: comprueba !copiar_bigint(&restante, monto) || antes de ejecutar esta rama. */
    if (!copiar_bigint(&restante, monto) || !bigint_init(&one, "1") || !bigint_init(&zero, "0") ||
        !construir_sufijos_stock(denominaciones, stock, &sufijos_raw))
    {
        bigint_free(&restante);
        bigint_free(&one);
        bigint_free(&zero);
        liberar_sufijos_stock(sufijos_raw, denominaciones != NULL ? denominaciones->len : 0);
        bigint_array_free(solucion);
        return 0;
    }

    sufijos.items = sufijos_raw;
    sufijos.len = denominaciones->len + 1;

    res = backtrack_stock(denominaciones, stock, &sufijos, &one, &zero, &restante, solucion, 0);

    bigint_free(&restante);
    bigint_free(&one);
    bigint_free(&zero);
    liberar_sufijos_stock(sufijos_raw, denominaciones->len);

    /* if: comprueba !res antes de ejecutar esta rama. */
    if (!res)
        bigint_array_free(solucion);
    return res;
}

/* funcion calcular_cambio_optimo_stock_con_limite: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo_stock_con_limite(const BigInt *monto, const BigIntArray *denominaciones,
                                            const BigIntArray *stock, size_t limite_monedas,
                                            BigIntArray *solucion)
{
    /* if: comprueba limite_monedas == 0 antes de ejecutar esta rama. */
    if (limite_monedas == 0)
        return calcular_cambio_optimo_stock(monto, denominaciones, stock, solucion);

    return calcular_cambio_optimo_stock_con_rango(monto, denominaciones, stock, 0, limite_monedas,
                                                  solucion);
}

/* funcion calcular_cambio_optimo_con_limite: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo_con_limite(const BigInt *monto, const BigIntArray *denominaciones,
                                      size_t limite_monedas, BigIntArray *solucion)
{
    /* if: comprueba limite_monedas == 0 antes de ejecutar esta rama. */
    if (limite_monedas == 0)
        return calcular_cambio_optimo(monto, denominaciones, solucion);

    return calcular_cambio_optimo_con_rango(monto, denominaciones, 0, limite_monedas, solucion);
}

static int calcular_cercano_una_denominacion_bigint(const BigInt *monto, const BigIntArray *denom,
                                                    const BigIntArray *stock, size_t min_monedas,
                                                    size_t max_monedas, BigInt *monto_cubierto,
                                                    BigIntArray *solucion);

/* A single denomination permits an exact large-range decision in constant
 * auxiliary space, unlike the general BigInt fallback with min>0. */
static int calcular_exacto_una_denominacion_bigint(const BigInt *monto, const BigIntArray *denom,
                                                   const BigIntArray *stock, size_t min_monedas,
                                                   size_t max_monedas, BigIntArray *solucion)
{
    BigInt cubierto = {0};
    int ok = calcular_cercano_una_denominacion_bigint(monto, denom, stock, min_monedas, max_monedas,
                                                      &cubierto, solucion);
    if (ok && bigint_compare(&cubierto, monto) != 0)
    {
        bigint_array_free(solucion);
        ok = 0;
    }
    bigint_free(&cubierto);
    return ok;
}

/*
 * Exact O(n) solver for a single-coin constraint. Also computes the closest
 * nonzero amount representable with exactly one coin, without allocating
 * proportional to the BigInt amount.
 */
static int calcular_cambio_una_moneda(const BigInt *monto, const BigIntArray *denom,
                                      const BigIntArray *stock, int cercano, BigInt *cubierto,
                                      BigIntArray *solucion)
{
    size_t mejor;
    size_t i;
    BigInt uno = {0};
    BigInt cero = {0};

    if (monto == NULL || denom == NULL || denom->items == NULL || denom->len == 0 ||
        solucion == NULL || (stock != NULL && (stock->items == NULL || stock->len != denom->len)))
        return 0;

    mejor = denom->len;
    for (i = 0; i < denom->len; ++i)
    {
        int cmp;
        if (bigint_is_zero(&denom->items[i]) || (stock != NULL && bigint_is_zero(&stock->items[i])))
            continue;
        cmp = bigint_compare(&denom->items[i], monto);
        if (cmp > 0 || (!cercano && cmp != 0))
            continue;
        if (mejor == denom->len || bigint_compare(&denom->items[i], &denom->items[mejor]) > 0)
            mejor = i;
    }

    if (mejor == denom->len || !bigint_init(&uno, "1") || !bigint_init(&cero, "0") ||
        !bigint_array_create(solucion, denom->len))
        goto fallo;

    for (i = 0; i < denom->len; ++i)
    {
        if (!bigint_array_set(solucion, i, i == mejor ? &uno : &cero))
            goto fallo;
    }
    if (cubierto != NULL && !copiar_bigint(cubierto, &denom->items[mejor]))
        goto fallo;

    bigint_free(&uno);
    bigint_free(&cero);
    return 1;

fallo:
    bigint_free(&uno);
    bigint_free(&cero);
    bigint_array_free(solucion);
    return 0;
}

static int minimo_residuos_escalado(const BigInt *amount, const BigIntArray *denom, size_t minimum,
                                    BigInt *covered, BigIntArray *result, int nearest);

/* funcion calcular_cambio_optimo_con_rango: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo_con_rango(const BigInt *monto, const BigIntArray *denominaciones,
                                     size_t min_monedas, size_t max_monedas, BigIntArray *solucion)
{
    int dp;

    /* if: comprueba monto == NULL || denominaciones == NULL || solucion == NULL antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || solucion == NULL)
        return 0;
    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
        return 0;

    if (min_monedas <= 1 && max_monedas == 1 && !bigint_is_zero(monto))
        return calcular_cambio_una_moneda(monto, denominaciones, NULL, 0, NULL, solucion);

    if (denominaciones->len == 1)
    {
        size_t small = 0;
        if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &small))
            return calcular_exacto_una_denominacion_bigint(monto, denominaciones, NULL, min_monedas,
                                                           max_monedas, solucion);
    }

    dp = calcular_dp_ilimitado_rango(monto, denominaciones, min_monedas, max_monedas, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
        return dp == DP_OK;

    if (testigo_corto_bigint(monto, denominaciones, NULL, min_monedas, max_monedas, solucion) == 1)
        return 1;

    /* A 5..8 piece witness remains exact for at most eight types. */
    if (denominaciones->len <= 8 &&
        testigo_corto_bigint(monto, denominaciones, NULL, (min_monedas > 5 ? min_monedas : 5),
                             (max_monedas < 8 ? max_monedas : 8), solucion) == 1)
        return 1;

    /* 9..12 coins: only a small denomination alphabet is affordable. */
    if (denominaciones->len <= 5 &&
        testigo_corto_bigint(monto, denominaciones, NULL, (min_monedas > 9 ? min_monedas : 9),
                             (max_monedas < 12 ? max_monedas : 12), solucion) == 1)
        return 1;

    /* Check 13..20 pieces only for at most four denominations. */
    if (denominaciones->len <= 4 &&
        testigo_corto_bigint(monto, denominaciones, NULL, (min_monedas > 13 ? min_monedas : 13),
                             (max_monedas < 20 ? max_monedas : 20), solucion) == 1)
        return 1;

    /* Recover exact feasibility with a positive lower bound without
       allocating a table proportional to an astronomical amount. */
    if (min_monedas > 0 && max_monedas == SIZE_MAX && denominaciones->len >= 3)
    {
        BigInt covered = {0};
        int rc =
            minimo_residuos_escalado(monto, denominaciones, min_monedas, &covered, solucion, 0);
        bigint_free(&covered);
        if (rc >= 0)
            return rc;
    }

    /*
     * Para montos BigInt fuera del tope DP mantenemos una ruta compatible con el
     * comportamiento previo: solo se soporta restriccion de maximo (min=0).
     */
    /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
    if (min_monedas == 0)
    {
        /* if: comprueba !calcular_cambio_optimo(monto, denominaciones, solucion) antes de ejecutar esta rama. */
        if (!calcular_cambio_optimo(monto, denominaciones, solucion))
            return 0;

        /* if: comprueba !solucion_cumple_max_monedas(solucion, max_monedas) antes de ejecutar esta rama. */
        if (!solucion_cumple_max_monedas(solucion, max_monedas))
        {
            bigint_array_free(solucion);
            return 0;
        }

        return 1;
    }

    return 0;
}

/* funcion calcular_cambio_optimo_stock_con_rango: contiene la logica principal de esta operacion. */
int calcular_cambio_optimo_stock_con_rango(const BigInt *monto, const BigIntArray *denominaciones,
                                           const BigIntArray *stock, size_t min_monedas,
                                           size_t max_monedas, BigIntArray *solucion)
{
    int dp;

    /* if: comprueba monto == NULL || denominaciones == NULL || stock == NULL || solucion... antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || stock == NULL || solucion == NULL)
        return 0;
    /* if: comprueba denominaciones->len != stock->len antes de ejecutar esta rama. */
    if (denominaciones->len != stock->len)
        return 0;
    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
        return 0;

    if (min_monedas <= 1 && max_monedas == 1 && !bigint_is_zero(monto))
        return calcular_cambio_una_moneda(monto, denominaciones, stock, 0, NULL, solucion);

    if (denominaciones->len == 1)
    {
        size_t small = 0;
        if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &small))
            return calcular_exacto_una_denominacion_bigint(monto, denominaciones, stock,
                                                           min_monedas, max_monedas, solucion);
    }

    dp = calcular_dp_stock_rango(monto, denominaciones, stock, min_monedas, max_monedas, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
        return dp == DP_OK;

    if (testigo_corto_bigint(monto, denominaciones, stock, min_monedas, max_monedas, solucion) == 1)
        return 1;

    /* A 5..8 piece witness remains exact for at most eight types. */
    if (denominaciones->len <= 8 &&
        testigo_corto_bigint(monto, denominaciones, stock, (min_monedas > 5 ? min_monedas : 5),
                             (max_monedas < 8 ? max_monedas : 8), solucion) == 1)
        return 1;

    /* 9..12 coins: only a small denomination alphabet is affordable. */
    if (denominaciones->len <= 5 &&
        testigo_corto_bigint(monto, denominaciones, stock, (min_monedas > 9 ? min_monedas : 9),
                             (max_monedas < 12 ? max_monedas : 12), solucion) == 1)
        return 1;

    /* Check 13..20 pieces only for at most four denominations. */
    if (denominaciones->len <= 4 &&
        testigo_corto_bigint(monto, denominaciones, stock, (min_monedas > 13 ? min_monedas : 13),
                             (max_monedas < 20 ? max_monedas : 20), solucion) == 1)
        return 1;

    /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
    if (min_monedas == 0)
    {
        /* if: comprueba !calcular_cambio_optimo_stock(monto, denominaciones, stock, solucion) antes de ejecutar esta rama. */
        if (!calcular_cambio_optimo_stock(monto, denominaciones, stock, solucion))
            return 0;

        /* if: comprueba !solucion_cumple_max_monedas(solucion, max_monedas) antes de ejecutar esta rama. */
        if (!solucion_cumple_max_monedas(solucion, max_monedas))
        {
            bigint_array_free(solucion);
            return 0;
        }

        return 1;
    }

    return 0;
}

/*
 * One-denomination nearest change is solvable exactly with arbitrary-size
 * integers. This route prevents the large-amount fallback from ignoring
 * min/max coin limits or rejecting legitimate partial coverage.
 */
static int calcular_cercano_una_denominacion_bigint(const BigInt *monto, const BigIntArray *denom,
                                                    const BigIntArray *stock, size_t min_monedas,
                                                    size_t max_monedas, BigInt *monto_cubierto,
                                                    BigIntArray *solucion)
{
    BigInt cantidad = {0}, resto = {0}, minimo = {0};
    BigInt maximo = {0}, cubierto = {0};
    int ok = 0;

    if (!monto || !denom || !denom->items || denom->len != 1 || !denom->items[0].digits ||
        bigint_is_zero(&denom->items[0]) || !monto_cubierto || !solucion ||
        (stock && (!stock->items || stock->len != 1)))
        return 0;

    if (!bigint_divmod(monto, &denom->items[0], &cantidad, &resto))
        goto cleanup;
    if (stock && bigint_compare(&cantidad, &stock->items[0]) > 0 &&
        !bigint_set(&cantidad, &stock->items[0]))
        goto cleanup;
    if (max_monedas != (size_t)-1)
    {
        if (!size_a_bigint(max_monedas, &maximo))
            goto cleanup;
        if (bigint_compare(&cantidad, &maximo) > 0 && !bigint_set(&cantidad, &maximo))
            goto cleanup;
    }
    if (!size_a_bigint(min_monedas, &minimo) || bigint_is_zero(&cantidad) ||
        bigint_compare(&cantidad, &minimo) < 0 ||
        !bigint_multiply(&cantidad, &denom->items[0], &cubierto))
        goto cleanup;

    if (!bigint_array_create(solucion, 1))
        goto cleanup;
    if (!bigint_array_set(solucion, 0, &cantidad) || !bigint_set(monto_cubierto, &cubierto))
    {
        bigint_array_free(solucion);
        goto cleanup;
    }
    ok = 1;

cleanup:
    bigint_free(&cantidad);
    bigint_free(&resto);
    bigint_free(&minimo);
    bigint_free(&maximo);
    bigint_free(&cubierto);
    return ok;
}

/*
 * Certified nearest change with at most two pieces. O(n^2) denomination
 * combinations and no allocation proportional to the requested BigInt.
 * For equal covered sums, one coin wins over two coins.
 */
static int calcular_cercano_hasta_dos_bigint(const BigInt *monto, const BigIntArray *denom,
                                             const BigIntArray *stock, size_t minimo,
                                             BigInt *cubierto, BigIntArray *solucion)
{
    BigInt cero = {0}, uno = {0}, dos = {0}, mejor = {0};
    size_t i, j, primero, segundo;
    int ok = 0, creado = 0;
    if (!monto || !monto->digits || !denom || !denom->items || !denom->len || denom->len > 256 ||
        !cubierto || !solucion || minimo > 2 ||
        (stock && (!stock->items || stock->len != denom->len)))
        return 0;
    primero = segundo = denom->len;
    if (!bigint_init(&cero, "0") || !bigint_init(&uno, "1") || !bigint_init(&dos, "2") ||
        !bigint_init(&mejor, "0"))
        goto fin;

    if (minimo <= 1)
    {
        for (i = 0; i < denom->len; ++i)
        {
            if (!denom->items[i].digits || bigint_is_zero(&denom->items[i]) ||
                (stock &&
                 (!stock->items[i].digits || bigint_compare(&stock->items[i], &uno) < 0)) ||
                bigint_compare(&denom->items[i], monto) > 0 ||
                bigint_compare(&denom->items[i], &mejor) <= 0)
                continue;
            if (!bigint_set(&mejor, &denom->items[i]))
                goto fin;
            primero = i;
            segundo = denom->len;
        }
    }

    for (i = 0; i < denom->len; ++i)
    {
        if (!denom->items[i].digits || bigint_is_zero(&denom->items[i]) ||
            (stock && (!stock->items[i].digits || bigint_compare(&stock->items[i], &uno) < 0)))
            continue;
        for (j = i; j < denom->len; ++j)
        {
            BigInt suma = {0};
            if (!denom->items[j].digits || bigint_is_zero(&denom->items[j]) ||
                (stock && (!stock->items[j].digits ||
                           bigint_compare(&stock->items[j], i == j ? &dos : &uno) < 0)))
                continue;
            if (!bigint_add(&denom->items[i], &denom->items[j], &suma))
                goto fin;
            if (bigint_compare(&suma, monto) <= 0 && bigint_compare(&suma, &mejor) > 0)
            {
                if (!bigint_set(&mejor, &suma))
                {
                    bigint_free(&suma);
                    goto fin;
                }
                primero = i;
                segundo = j;
            }
            bigint_free(&suma);
        }
    }

    if (primero == denom->len || !bigint_array_create(solucion, denom->len))
        goto fin;
    creado = 1;
    for (i = 0; i < denom->len; ++i)
    {
        const BigInt *cantidad = (i == primero && i == segundo)   ? &dos
                                 : (i == primero || i == segundo) ? &uno
                                                                  : &cero;
        if (!bigint_array_set(solucion, i, cantidad))
            goto fin;
    }
    if (!bigint_set(cubierto, &mejor))
        goto fin;
    ok = 1;
fin:
    if (!ok && creado)
        bigint_array_free(solucion);
    bigint_free(&cero);
    bigint_free(&uno);
    bigint_free(&dos);
    bigint_free(&mejor);
    return ok;
}

/* A maximum-piece witness certifies coverage, not the minimum feasible
 * number of pieces. Refine at that SAME amount, never reducing coverage.
 * If the unrestricted minimum misses the lower bound, try the exact range
 * only when its allocation and work are bounded. Retain the valid witness
 * when refinement is outside the budget. */
static size_t contar_piezas_dp(const BigIntArray *plan, size_t cap)
{
    size_t total = 0;
    for (size_t i = 0; i < plan->len; ++i)
    {
        size_t count = 0;
        if (!bigint_a_size_limitado(&plan->items[i], cap - total, &count))
            return SIZE_MAX;
        total += count;
    }
    return total;
}

static void refinar_minimo_cercano(const BigIntArray *denom, const BigIntArray *stock,
                                   size_t covered, size_t minimum, BigIntArray *solution)
{
    const size_t budget = 1000000;
    size_t upper = contar_piezas_dp(solution, covered);
    if (upper == SIZE_MAX || upper <= minimum)
        return;
    if (stock && denom->len > budget / (covered + 1))
        return;
    BigInt amount = {0};
    BigIntArray plan = {0};
    if (!size_a_bigint(covered, &amount))
        return;
    int status = stock ? calcular_dp_stock(&amount, denom, stock, &plan)
                       : calcular_dp_ilimitado(&amount, denom, &plan);
    if (status == DP_OK)
    {
        size_t count = contar_piezas_dp(&plan, covered);
        if (count != SIZE_MAX && count >= minimum && count < upper)
        {
            bigint_array_free(solution);
            *solution = plan;
            bigint_free(&amount);
            return;
        }
    }
    bigint_array_free(&plan);
    /* There is already a feasible upper witness. Only strictly better
       candidates need to be searched; cap states and estimated transitions. */
    if (upper <= budget / (covered + 1) && denom->len <= 32 &&
        (!stock || upper * (covered + 1) <= budget / 8))
    {
        status = stock ? calcular_dp_stock_rango(&amount, denom, stock, minimum, upper - 1, &plan)
                       : calcular_dp_ilimitado_rango(&amount, denom, minimum, upper - 1, &plan);
        if (status == DP_OK)
        {
            bigint_array_free(solution);
            *solution = plan;
            plan = (BigIntArray){0};
        }
        bigint_array_free(&plan);
    }
    bigint_free(&amount);
}

/* funcion calcular_cambio_cercano_con_rango: contiene la logica principal de esta operacion. */
/* For a smallest coin m, every representation of S has
 * m*pieces = S - sum(d-m). Minimize this nonnegative penalty over residues
 * modulo m, breaking ties by representative amount. Once the representative
 * fits, padding with m-coins achieves the proven maximum piece count.
 * Examine at most m candidate sums in descending order; residue zero is
 * feasible whenever amount >= m*minimum. Never skip an uncertified candidate.
 * The bounded graph is independent of the number of digits of the amount.
 */
static int cercano_minimo_residuos(const BigInt *amount, const BigIntArray *denom, size_t minimum,
                                   BigInt *covered, BigIntArray *result, int nearest)
{
    enum
    {
        MOD_LIMIT = 1024,
        TYPE_LIMIT = 256,
        VALUE_LIMIT = 50000
    };
    const size_t cap = (size_t)MOD_LIMIT * VALUE_LIMIT + MOD_LIMIT;
    size_t values[TYPE_LIMIT], counts[TYPE_LIMIT] = {0};
    size_t *penalty = NULL, *base = NULL, *parent = NULL, *coin = NULL;
    unsigned char *done = NULL;
    size_t m = VALUE_LIMIT + 1, mi = 0, rem = 0, available = 0, room = 0;
    BigInt divisor = {0}, bound = {0}, minCost = {0}, surplus = {0}, q = {0}, r = {0};
    BigInt gap = {0}, candidate = {0}, rep = {0}, extra = {0}, padding = {0}, rest = {0};
    int rc = -1;
    if (!amount || !amount->digits || !denom || !denom->items || denom->len < 3 ||
        denom->len > TYPE_LIMIT || !minimum || !covered || !result)
        return -1;
    for (size_t i = 0; i < denom->len; ++i)
    {
        if (!bigint_a_size_limitado(&denom->items[i], VALUE_LIMIT, &values[i]) || !values[i])
            return -1;
        if (values[i] < m)
        {
            m = values[i];
            mi = i;
        }
    }
    if (m > MOD_LIMIT)
        return -1;
    if (!size_a_bigint(m, &divisor) || !size_a_bigint(minimum, &bound) ||
        !bigint_multiply(&divisor, &bound, &minCost))
        goto cleanup;
    if (bigint_compare(amount, &minCost) < 0)
    {
        rc = 0;
        goto cleanup;
    }
    if (!bigint_subtract(amount, &minCost, &surplus) ||
        !bigint_a_size_con_tope(&surplus, cap, &room) ||
        !bigint_a_size_con_tope(amount, cap, &available) ||
        !bigint_divmod(amount, &divisor, &q, &r) || !bigint_a_size_limitado(&r, m - 1, &rem))
        goto cleanup;

    penalty = malloc(m * sizeof(*penalty));
    base = malloc(m * sizeof(*base));
    parent = malloc(m * sizeof(*parent));
    coin = malloc(m * sizeof(*coin));
    done = calloc(m, sizeof(*done));
    if (!penalty || !base || !parent || !coin || !done)
        goto cleanup;
    for (size_t i = 0; i < m; ++i)
        penalty[i] = base[i] = parent[i] = coin[i] = SIZE_MAX;
    penalty[0] = base[0] = 0;
    for (size_t iteration = 0; iteration < m; ++iteration)
    {
        size_t u = SIZE_MAX;
        for (size_t i = 0; i < m; ++i)
            if (!done[i] && penalty[i] != SIZE_MAX &&
                (u == SIZE_MAX || penalty[i] < penalty[u] ||
                 (penalty[i] == penalty[u] && base[i] < base[u])))
                u = i;
        if (u == SIZE_MAX)
            break;
        done[u] = 1;
        for (size_t i = 0; i < denom->len; ++i)
        {
            size_t d = values[i], v = (u + d) % m;
            if (d == m || done[v])
                continue;
            size_t np = penalty[u] + d - m, nb = base[u] + d;
            if (np < penalty[v] || (np == penalty[v] && nb < base[v]))
            {
                penalty[v] = np;
                base[v] = nb;
                parent[v] = u;
                coin[v] = i;
            }
        }
    }
    for (size_t delta = 0; delta < (nearest ? m : 1); ++delta)
    {
        size_t target = (rem + m - delta) % m;
        if (penalty[target] == SIZE_MAX || penalty[target] + delta > room)
            continue;
        /* A lower-penalty path might not fit; another path may still work.
           In that case the graph cannot certify this candidate. */
        if (base[target] + delta > available)
            goto cleanup;
        for (size_t v = target, steps = 0; v != 0; v = parent[v])
        {
            if (++steps >= m || coin[v] >= denom->len || parent[v] >= m)
                goto cleanup;
            ++counts[coin[v]];
        }
        if (!size_a_bigint(delta, &gap) || !bigint_subtract(amount, &gap, &candidate) ||
            !size_a_bigint(base[target], &rep) || !bigint_subtract(&candidate, &rep, &extra) ||
            !bigint_divmod(&extra, &divisor, &padding, &rest) || !bigint_is_zero(&rest) ||
            !cargar_solucion_size(counts, denom->len, result))
            goto cleanup;
        if (!bigint_array_set(result, mi, &padding) || !bigint_set(covered, &candidate))
        {
            bigint_array_free(result);
            goto cleanup;
        }
        rc = 1;
        goto cleanup;
    }
    if (!nearest)
        rc = 0;
cleanup:
    free(penalty);
    free(base);
    free(parent);
    free(coin);
    free(done);
    bigint_free(&divisor);
    bigint_free(&bound);
    bigint_free(&minCost);
    bigint_free(&surplus);
    bigint_free(&q);
    bigint_free(&r);
    bigint_free(&gap);
    bigint_free(&candidate);
    bigint_free(&rep);
    bigint_free(&extra);
    bigint_free(&padding);
    bigint_free(&rest);
    return rc;
}

/* Normalize a common unit before trying the bounded residue graph.
 * Counts are unchanged; exact requests reject a nonzero remainder.
 * Native-sized denomination inputs are sufficient for this normalization;
 * larger denominations retain the previous fallback.
 */
static int minimo_residuos_escalado(const BigInt *amount, const BigIntArray *denom, size_t minimum,
                                    BigInt *covered, BigIntArray *result, int nearest)
{
    int rc = cercano_minimo_residuos(amount, denom, minimum, covered, result, nearest);
    size_t unit = 0, values[256];
    BigInt factor = {0}, scaled = {0}, remainder = {0}, value = {0}, normalized = {0};
    BigIntArray types = {0};
    if (rc >= 0 || !amount || !amount->digits || !denom || !denom->items || denom->len < 3 ||
        denom->len > 256 || !minimum || !covered || !result)
        return rc;
    for (size_t i = 0; i < denom->len; ++i)
    {
        if (!bigint_a_size_limitado(&denom->items[i], SIZE_MAX, &values[i]) || !values[i])
            return -1;
        size_t x = values[i];
        while (x)
        {
            size_t rem = unit % x;
            unit = x;
            x = rem;
        }
    }
    if (unit <= 1)
        return -1;
    if (!size_a_bigint(unit, &factor) || !bigint_divmod(amount, &factor, &scaled, &remainder))
        goto cleanup;
    if (!nearest && !bigint_is_zero(&remainder))
    {
        rc = 0;
        goto cleanup;
    }
    if (!bigint_array_create(&types, denom->len))
        goto cleanup;
    for (size_t i = 0; i < denom->len; ++i)
        if (!size_a_bigint(values[i] / unit, &value) || !bigint_array_set(&types, i, &value))
            goto cleanup;
    rc = cercano_minimo_residuos(&scaled, &types, minimum, &normalized, result, nearest);
    if (rc == 1 && !bigint_multiply(&normalized, &factor, covered))
    {
        bigint_array_free(result);
        rc = -1;
    }
cleanup:
    bigint_free(&factor);
    bigint_free(&scaled);
    bigint_free(&remainder);
    bigint_free(&value);
    bigint_free(&normalized);
    bigint_array_free(&types);
    return rc;
}

int calcular_cambio_cercano_con_rango(const BigInt *monto, const BigIntArray *denominaciones,
                                      size_t min_monedas, size_t max_monedas,
                                      BigInt *monto_cubierto, BigIntArray *solucion)
{
    int dp;
    size_t cubierto_size = 0;

    /* if: comprueba monto == NULL || denominaciones == NULL || monto_cubierto == NULL ||... antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || monto_cubierto == NULL || solucion == NULL)
        return 0;
    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
        return 0;

    if (min_monedas <= 1 && max_monedas == 1)
        return calcular_cambio_una_moneda(monto, denominaciones, NULL, 1, monto_cubierto, solucion);

    if (max_monedas == 2 && denominaciones->len <= 256)
        return calcular_cercano_hasta_dos_bigint(monto, denominaciones, NULL, min_monedas,
                                                 monto_cubierto, solucion);

    if (denominaciones->len == 1)
    {
        size_t small_amount = 0;
        if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
            return calcular_cercano_una_denominacion_bigint(
                monto, denominaciones, NULL, min_monedas, max_monedas, monto_cubierto, solucion);
    }

    if (min_monedas > 0 && max_monedas == SIZE_MAX)
    {
        size_t small_amount = 0;
        if (bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
        {
            dp = calcular_dp_ilimitado_cercano_minimo(denominaciones, small_amount, min_monedas,
                                                      &cubierto_size, solucion);
            if (dp != DP_NO_APLICA)
            {
                if (dp != DP_OK)
                    return 0;
                refinar_minimo_cercano(denominaciones, NULL, cubierto_size, min_monedas, solucion);
                if (!size_a_bigint(cubierto_size, monto_cubierto))
                {
                    bigint_array_free(solucion);
                    return 0;
                }
                return 1;
            }
            /* Never fall back to the quadratic coin-count matrix after this
               bounded-memory solver failed to allocate or validate inputs. */
            return 0;
        }
    }

    if (denominaciones->len == 2 && max_monedas == SIZE_MAX)
    {
        size_t small_amount = 0;
        if (min_monedas > 0 || !bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
        {
            int two = cercano_dos_denominaciones_bigint(monto, denominaciones, min_monedas,
                                                        monto_cubierto, solucion);
            if (two >= 0)
                return two;
        }
    }

    if (min_monedas > 0 && max_monedas == SIZE_MAX && denominaciones->len >= 3)
    {
        int residue = minimo_residuos_escalado(monto, denominaciones, min_monedas, monto_cubierto,
                                               solucion, 1);
        if (residue >= 0)
            return residue;
    }

    dp = calcular_dp_ilimitado_cercano_rango(monto, denominaciones, min_monedas, max_monedas,
                                             &cubierto_size, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
    {
        /* if: comprueba dp != DP_OK antes de ejecutar esta rama. */
        if (dp != DP_OK)
            return 0;

        return size_a_bigint(cubierto_size, monto_cubierto);
    }

    /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
    if (min_monedas == 0)
    {
        /* if: comprueba !calcular_cambio_optimo(monto, denominaciones, solucion) antes de ejecutar esta rama. */
        if (!calcular_cambio_optimo(monto, denominaciones, solucion))
            return 0;

        // A BigInt fallback must not violate the requested maximum.
        if (!solucion_cumple_max_monedas(solucion, max_monedas) ||
            !copiar_bigint(monto_cubierto, monto))
        {
            bigint_array_free(solucion);
            return 0;
        }
        return 1;
    }

    return 0;
}

/* funcion calcular_cambio_cercano_stock_con_rango: contiene la logica principal de esta operacion. */
int calcular_cambio_cercano_stock_con_rango(const BigInt *monto, const BigIntArray *denominaciones,
                                            const BigIntArray *stock, size_t min_monedas,
                                            size_t max_monedas, BigInt *monto_cubierto,
                                            BigIntArray *solucion)
{
    int dp;
    size_t cubierto_size = 0;

    /* if: comprueba monto == NULL || denominaciones == NULL || stock == NULL || monto_cub... antes de ejecutar esta rama. */
    if (monto == NULL || denominaciones == NULL || stock == NULL || monto_cubierto == NULL ||
        solucion == NULL)
        return 0;
    /* if: comprueba denominaciones->len != stock->len antes de ejecutar esta rama. */
    if (denominaciones->len != stock->len)
        return 0;
    /* if: comprueba min_monedas > max_monedas antes de ejecutar esta rama. */
    if (min_monedas > max_monedas)
        return 0;

    if (min_monedas <= 1 && max_monedas == 1)
        return calcular_cambio_una_moneda(monto, denominaciones, stock, 1, monto_cubierto,
                                          solucion);

    if (max_monedas == 2 && denominaciones->len <= 256)
        return calcular_cercano_hasta_dos_bigint(monto, denominaciones, stock, min_monedas,
                                                 monto_cubierto, solucion);

    if (denominaciones->len == 1)
    {
        size_t small_amount = 0;
        if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
            return calcular_cercano_una_denominacion_bigint(
                monto, denominaciones, stock, min_monedas, max_monedas, monto_cubierto, solucion);
    }

    if (denominaciones->len == 2 && min_monedas == 0 && max_monedas == SIZE_MAX)
    {
        size_t small_amount = 0;
        if (!bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
        {
            int exact = cercano_dos_denominaciones_stock_size(monto, denominaciones, stock,
                                                              monto_cubierto, solucion);
            if (exact >= 0)
                return exact;
        }
    }

    if (min_monedas > 0 && max_monedas == SIZE_MAX)
    {
        size_t small_amount = 0;
        if (bigint_a_size_limitado(monto, DP_MONTO_MAX, &small_amount))
        {
            dp = calcular_dp_stock_cercano_minimo(denominaciones, stock, small_amount, min_monedas,
                                                  &cubierto_size, solucion);
            if (dp != DP_NO_APLICA)
            {
                if (dp != DP_OK)
                    return 0;
                refinar_minimo_cercano(denominaciones, stock, cubierto_size, min_monedas, solucion);
                if (!size_a_bigint(cubierto_size, monto_cubierto))
                {
                    bigint_array_free(solucion);
                    return 0;
                }
                return 1;
            }
            /* Do not retry with the much larger (amount, piece-count) matrix. */
            return 0;
        }
    }

    dp = calcular_dp_stock_cercano_rango(monto, denominaciones, stock, min_monedas, max_monedas,
                                         &cubierto_size, solucion);
    /* if: comprueba dp != DP_NO_APLICA antes de ejecutar esta rama. */
    if (dp != DP_NO_APLICA)
    {
        /* if: comprueba dp != DP_OK antes de ejecutar esta rama. */
        if (dp != DP_OK)
            return 0;

        return size_a_bigint(cubierto_size, monto_cubierto);
    }

    /* if: comprueba min_monedas == 0 antes de ejecutar esta rama. */
    if (min_monedas == 0)
    {
        /* if: comprueba !calcular_cambio_optimo_stock(monto, denominaciones, stock, solucion) antes de ejecutar esta rama. */
        if (!calcular_cambio_optimo_stock(monto, denominaciones, stock, solucion))
            return 0;

        // A BigInt fallback must not violate the requested maximum.
        if (!solucion_cumple_max_monedas(solucion, max_monedas) ||
            !copiar_bigint(monto_cubierto, monto))
        {
            bigint_array_free(solucion);
            return 0;
        }
        return 1;
    }

    return 0;
}
