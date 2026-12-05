#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "bigint.h"
#include "algoritmo_cambio.h"

static int fallos = 0;

/* funcion check_int: contiene la logica principal de esta operacion. */
static void check_int(int condicion, const char *mensaje)
{
    /* if: comprueba !condicion antes de ejecutar esta rama. */
    if (!condicion)
    {
        printf("FAIL: %s\n", mensaje);
        fallos++;
    }
}

/* funcion check_bigint_texto: contiene la logica principal de esta operacion. */
static void check_bigint_texto(const BigInt *valor, const char *esperado, const char *mensaje)
{
    /* if: comprueba valor == NULL || valor->digits == NULL || strcmp(valor->digits, esper... antes de ejecutar esta rama. */
    if (valor == NULL || valor->digits == NULL || strcmp(valor->digits, esperado) != 0)
    {
        printf("FAIL: %s (esperado=%s, obtenido=%s)\n", mensaje, esperado,
               valor != NULL && valor->digits != NULL ? valor->digits : "(null)");
        fallos++;
    }
}

/* funcion crear_arreglo: contiene la logica principal de esta operacion. */
static int crear_arreglo(BigIntArray *arr, const char *const *valores, size_t len)
{
    size_t i;

    /* if: comprueba !bigint_array_create(arr, len) antes de ejecutar esta rama. */
    if (!bigint_array_create(arr, len))
        return 0;

    /* for: itera segun i = 0; i < len; i++ para recorrer el bloque. */
    for (i = 0; i < len; i++)
    {
        BigInt tmp = {0};

        /* if: comprueba !bigint_init(&tmp, valores[i]) || antes de ejecutar esta rama. */
        if (!bigint_init(&tmp, valores[i]) || !bigint_array_set(arr, i, &tmp))
        {
            bigint_free(&tmp);
            bigint_array_free(arr);
            return 0;
        }

        bigint_free(&tmp);
    }

    return 1;
}

/* funcion check_arreglo_texto: contiene la logica principal de esta operacion. */
static void check_arreglo_texto(const BigIntArray *arr, const char *const *esperado, size_t len,
                                const char *mensaje)
{
    size_t i;

    /* if: comprueba arr == NULL || arr->items == NULL || arr->len != len antes de ejecutar esta rama. */
    if (arr == NULL || arr->items == NULL || arr->len != len)
    {
        printf("FAIL: %s (longitud inesperada)\n", mensaje);
        fallos++;
        return;
    }

    /* for: itera segun i = 0; i < len; i++ para recorrer el bloque. */
    for (i = 0; i < len; i++)
    {
        /* if: comprueba strcmp(arr->items[i].digits, esperado[i]) != 0 antes de ejecutar esta rama. */
        if (strcmp(arr->items[i].digits, esperado[i]) != 0)
        {
            printf("FAIL: %s en indice %zu (esperado=%s, obtenido=%s)\n", mensaje, i, esperado[i],
                   arr->items[i].digits);
            fallos++;
        }
    }
}

/* funcion test_bigint_basico: contiene la logica principal de esta operacion. */
static void test_bigint_basico(void)
{
    BigInt a = {0};
    BigInt b = {0};
    BigInt out = {0};
    BigInt q = {0};
    BigInt r = {0};

    check_int(bigint_init(&a, "00012345678901234567890"),
              "inicializa bigint con ceros a la izquierda");
    check_int(bigint_init(&b, "9876543210"), "inicializa segundo bigint");
    check_bigint_texto(&a, "12345678901234567890", "normaliza bigint");

    check_int(bigint_add(&a, &b, &out), "suma bigint");
    check_bigint_texto(&out, "12345678911111111100", "resultado suma");

    check_int(bigint_subtract(&a, &b, &out), "resta bigint");
    check_bigint_texto(&out, "12345678891358024680", "resultado resta");

    bigint_free(&a);
    bigint_free(&b);
    check_int(bigint_init(&a, "12345"), "inicializa multiplicando");
    check_int(bigint_init(&b, "6789"), "inicializa multiplicador");
    check_int(bigint_multiply(&a, &b, &out), "multiplica bigint");
    check_bigint_texto(&out, "83810205", "resultado multiplicacion");

    bigint_free(&a);
    bigint_free(&b);
    check_int(bigint_init(&a, "123456789"), "inicializa dividendo");
    check_int(bigint_init(&b, "97"), "inicializa divisor");
    check_int(bigint_divmod(&a, &b, &q, &r), "divide bigint");
    check_bigint_texto(&q, "1272750", "cociente division");
    check_bigint_texto(&r, "39", "resto division");

    bigint_free(&a);
    bigint_free(&b);
    bigint_free(&out);
    bigint_free(&q);
    bigint_free(&r);
}

/* funcion test_cambio_no_canonico_ilimitado: contiene la logica principal de esta operacion. */
static void test_cambio_no_canonico_ilimitado(void)
{
    const char *denom_txt[] = {"4", "3", "1"};
    const char *esperado[] = {"0", "2", "0"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "6"), "inicializa monto no canonico");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones no canonicas");
    check_int(calcular_cambio_optimo(&monto, &denom, &solucion),
              "calcula cambio no canonico ilimitado");
    check_arreglo_texto(&solucion, esperado, 3, "elige minimo numero de monedas en modo ilimitado");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_no_canonico_con_stock: contiene la logica principal de esta operacion. */
static void test_cambio_no_canonico_con_stock(void)
{
    const char *denom_txt[] = {"4", "3", "1"};
    const char *stock_txt[] = {"1", "2", "10"};
    const char *esperado[] = {"0", "2", "0"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "6"), "inicializa monto con stock");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones con stock");
    check_int(crear_arreglo(&stock, stock_txt, 3), "crea stock");
    check_int(calcular_cambio_optimo_stock(&monto, &denom, &stock, &solucion),
              "calcula cambio no canonico con stock");
    check_arreglo_texto(&solucion, esperado, 3, "elige minimo numero de monedas respetando stock");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&solucion);
}

/* funcion test_sin_solucion_con_stock: contiene la logica principal de esta operacion. */
static void test_sin_solucion_con_stock(void)
{
    const char *denom_txt[] = {"5", "3"};
    const char *stock_txt[] = {"0", "1"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "10"), "inicializa monto sin solucion");
    check_int(crear_arreglo(&denom, denom_txt, 2), "crea denominaciones sin solucion");
    check_int(crear_arreglo(&stock, stock_txt, 2), "crea stock insuficiente");
    check_int(!calcular_cambio_optimo_stock(&monto, &denom, &stock, &solucion),
              "detecta ausencia de solucion con stock");
    check_int(solucion.items == NULL && solucion.len == 0, "libera solucion fallida");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_cercano_con_rango_ilimitado: contiene la logica principal de esta operacion. */
static void test_cambio_cercano_con_rango_ilimitado(void)
{
    const char *denom_txt[] = {"10", "4"};
    const char *esperado[] = {"0", "1"};
    BigInt monto = {0};
    BigInt cubierto = {0};
    BigIntArray denom = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "7"), "inicializa monto cercano ilimitado");
    check_int(crear_arreglo(&denom, denom_txt, 2), "crea denominaciones cercano ilimitado");
    check_int(calcular_cambio_cercano_con_rango(&monto, &denom, 1, 1, &cubierto, &solucion),
              "calcula cambio cercano con rango en modo ilimitado");
    check_bigint_texto(&cubierto, "4", "monto cubierto cercano ilimitado");
    check_arreglo_texto(&solucion, esperado, 2, "combinacion cercana ilimitada esperada");

    bigint_free(&monto);
    bigint_free(&cubierto);
    bigint_array_free(&denom);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_cercano_con_rango_stock: contiene la logica principal de esta operacion. */
static void test_cambio_cercano_con_rango_stock(void)
{
    const char *denom_txt[] = {"10", "4", "1"};
    const char *stock_txt[] = {"1", "1", "0"};
    const char *esperado[] = {"1", "1", "0"};
    BigInt monto = {0};
    BigInt cubierto = {0};
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "15"), "inicializa monto cercano con stock");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones cercano con stock");
    check_int(crear_arreglo(&stock, stock_txt, 3), "crea stock cercano");
    check_int(
        calcular_cambio_cercano_stock_con_rango(&monto, &denom, &stock, 2, 2, &cubierto, &solucion),
        "calcula cambio cercano con rango en modo stock");
    check_bigint_texto(&cubierto, "14", "monto cubierto cercano con stock");
    check_arreglo_texto(&solucion, esperado, 3, "combinacion cercana con stock esperada");

    bigint_free(&monto);
    bigint_free(&cubierto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_exacto_con_rango_ilimitado: contiene la logica principal de esta operacion. */
static void test_cambio_exacto_con_rango_ilimitado(void)
{
    const char *denom_txt[] = {"10", "6", "1"};
    const char *esperado[] = {"0", "2", "0"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "12"), "inicializa monto exacto con rango");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones exacto con rango");
    check_int(calcular_cambio_optimo_con_rango(&monto, &denom, 2, 2, &solucion),
              "calcula cambio exacto con dos monedas");
    check_arreglo_texto(&solucion, esperado, 3, "combinacion exacta con rango esperada");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_exacto_con_rango_stock: contiene la logica principal de esta operacion. */
static void test_cambio_exacto_con_rango_stock(void)
{
    const char *denom_txt[] = {"10", "6", "1"};
    const char *stock_txt[] = {"1", "2", "10"};
    const char *esperado[] = {"0", "2", "0"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "12"), "inicializa monto exacto con stock y rango");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones exacto con stock y rango");
    check_int(crear_arreglo(&stock, stock_txt, 3), "crea stock exacto con rango");
    check_int(calcular_cambio_optimo_stock_con_rango(&monto, &denom, &stock, 2, 2, &solucion),
              "calcula cambio exacto con stock y rango");
    check_arreglo_texto(&solucion, esperado, 3, "combinacion exacta con stock y rango esperada");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&solucion);
}

/* funcion test_limite_monedas_ilimitado: contiene la logica principal de esta operacion. */
static void test_limite_monedas_ilimitado(void)
{
    const char *denom_txt[] = {"9", "6", "3"};
    const char *esperado[] = {"1", "0", "1"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "12"), "inicializa monto con limite ilimitado");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones con limite ilimitado");
    check_int(calcular_cambio_optimo_con_limite(&monto, &denom, 2, &solucion),
              "calcula cambio exacto dentro del limite");
    check_arreglo_texto(&solucion, esperado, 3, "respeta limite de monedas en modo ilimitado");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&solucion);
}

/* funcion test_limite_monedas_stock_sin_solucion: contiene la logica principal de esta operacion. */
static void test_limite_monedas_stock_sin_solucion(void)
{
    const char *denom_txt[] = {"10", "6", "1"};
    const char *stock_txt[] = {"1", "1", "10"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "12"), "inicializa monto sin solucion por limite y stock");
    check_int(crear_arreglo(&denom, denom_txt, 3),
              "crea denominaciones sin solucion por limite y stock");
    check_int(crear_arreglo(&stock, stock_txt, 3), "crea stock sin solucion por limite y stock");
    check_int(!calcular_cambio_optimo_stock_con_limite(&monto, &denom, &stock, 2, &solucion),
              "detecta ausencia de solucion por limite y stock");
    check_int(solucion.items == NULL && solucion.len == 0,
              "no deja solucion parcial tras fallo por limite y stock");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_array_free(&solucion);
}

/* funcion test_cambio_cero_con_rango: contiene la logica principal de esta operacion. */
static void test_cambio_cero_con_rango(void)
{
    const char *denom_txt[] = {"10", "5", "1"};
    const char *esperado[] = {"0", "0", "0"};
    BigInt monto = {0};
    BigIntArray denom = {0};
    BigIntArray solucion = {0};

    check_int(bigint_init(&monto, "0"), "inicializa monto cero");
    check_int(crear_arreglo(&denom, denom_txt, 3), "crea denominaciones para monto cero");
    check_int(calcular_cambio_optimo_con_rango(&monto, &denom, 0, 3, &solucion),
              "resuelve monto cero cuando el minimo permitido es cero");
    check_arreglo_texto(&solucion, esperado, 3, "devuelve vector nulo para monto cero");

    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&solucion);
}

/* funcion main: contiene la logica principal de esta operacion. */
static void test_cercano_bigint_un_tipo(void)
{
    const char *denom_text[] = {"50000"};
    const char *stock_text[] = {"2"};
    const char *una[] = {"1"};
    const char *dos[] = {"2"};
    BigInt monto = {0}, cubierto = {0};
    BigIntArray denom = {0}, stock = {0}, solucion = {0};

    check_int(bigint_init(&monto, "50001"), "crea importe fuera de DP");
    check_int(crear_arreglo(&denom, denom_text, 1), "denominacion unica grande");
    check_int(crear_arreglo(&stock, stock_text, 1), "stock acotado del importe");
    check_int(calcular_cambio_cercano_con_rango(&monto, &denom, 0, 1, &cubierto, &solucion),
              "cercano grande exacto con maximo");
    check_bigint_texto(&cubierto, "50000", "cercano grande cubierto");
    check_arreglo_texto(&solucion, una, 1, "cercano grande cantidad maxima");
    bigint_free(&cubierto);
    bigint_array_free(&solucion);

    check_int(
        calcular_cambio_cercano_stock_con_rango(&monto, &denom, &stock, 1, 1, &cubierto, &solucion),
        "cercano grande stock y rango");
    check_bigint_texto(&cubierto, "50000", "cercano grande stock cubierto");
    check_arreglo_texto(&solucion, una, 1, "cercano grande stock cantidad");
    bigint_free(&cubierto);
    bigint_array_free(&solucion);
    check_int(!calcular_cambio_cercano_stock_con_rango(&monto, &denom, &stock, 3, 3, &cubierto,
                                                       &solucion),
              "cercano grande minimo imposible");
    bigint_free(&cubierto);
    bigint_array_free(&solucion);

    bigint_free(&monto);
    check_int(bigint_init(&monto, "150000"), "importe grande con dos piezas");
    check_int(
        calcular_cambio_cercano_stock_con_rango(&monto, &denom, &stock, 0, 3, &cubierto, &solucion),
        "stock limita cercano alto");
    check_bigint_texto(&cubierto, "100000", "stock cercano cubierto");
    check_arreglo_texto(&solucion, dos, 1, "stock cercano usa dos piezas");

    bigint_free(&cubierto);
    bigint_array_free(&solucion);
    bigint_free(&monto);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
}

static void test_bigint_rango_exacto_un_tipo(void)
{
    const char *d[] = {"50001"};
    const char *stocks[] = {"1"};
    const char *expected[] = {"1"};
    BigInt amount = {0};
    BigIntArray denom = {0}, stock = {0}, result = {0};
    check_int(bigint_init(&amount, "50001"), "importe unico rango BigInt");
    check_int(crear_arreglo(&denom, d, 1), "denominacion unica");
    check_int(crear_arreglo(&stock, stocks, 1), "stock una unidad");
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 1, 1, &result),
              "acepta minimo positivo por encima del umbral");
    check_arreglo_texto(&result, expected, 1, "rango exacto con 1 pieza");
    bigint_array_free(&result);
    check_int(calcular_cambio_optimo_stock_con_rango(&amount, &denom, &stock, 1, 1, &result),
              "stock rango positivo BigInt");
    check_arreglo_texto(&result, expected, 1, "stock BigInt 1 pieza");
    bigint_array_free(&result);
    check_int(!calcular_cambio_optimo_stock_con_rango(&amount, &denom, &stock, 0, 0, &result),
              "rechaza maximo cero con importe positivo");
    bigint_array_free(&result);
    check_int(!calcular_cambio_optimo_con_rango(&amount, &denom, 2, 2, &result),
              "rechaza dos piezas cuando solo existe una");
    bigint_array_free(&result);
    bigint_free(&amount);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
}

static void test_cercano_bigint_dos_tipos(void)
{
    const char *d[] = {"50000", "30000"};
    const char *first[] = {"1", "0"};
    const char *second[] = {"11", "2"};
    BigIntArray denom = {0}, solucion = {0};
    BigInt monto = {0}, cubierto = {0};

    check_int(crear_arreglo(&denom, d, 2), "cercano dos denom inicializadas");
    check_int(bigint_init(&monto, "50001"), "cercano dos monto fuera DP");
    check_int(calcular_cambio_cercano_con_rango(&monto, &denom, 0, SIZE_MAX, &cubierto, &solucion),
              "cercano dos cubre parcial grande");
    check_bigint_texto(&cubierto, "50000", "cercano dos monto correcto");
    check_arreglo_texto(&solucion, first, 2, "cercano dos piezas minimas");
    bigint_array_free(&solucion);
    bigint_free(&cubierto);
    bigint_free(&monto);

    check_int(bigint_init(&monto, "610001"), "cercano dos monto no canonico");
    check_int(calcular_cambio_cercano_con_rango(&monto, &denom, 0, SIZE_MAX, &cubierto, &solucion),
              "cercano dos soluciona no canonico");
    check_bigint_texto(&cubierto, "610000", "cercano dos mejor monto mixto");
    check_arreglo_texto(&solucion, second, 2, "cercano dos usa minimo de piezas");
    bigint_array_free(&solucion);
    bigint_free(&cubierto);
    bigint_free(&monto);
    bigint_array_free(&denom);
}

static void test_cercano_bigint_dos_tipos_stock_mas_512(void)
{
    const char *coins[] = {"50000", "29999"};
    const char *s1[] = {"1000", "1000"}, *s2[] = {"1", "513"}, *s3[] = {"0", "513"};
    const char *e1[] = {"10", "0"}, *e2[] = {"1", "15"}, *e3[] = {"0", "16"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denom = {0}, stock = {0}, answer = {0};

    check_int(bigint_init(&amount, "500001"), "dos tipos stock monto > limite DP");
    check_int(crear_arreglo(&denom, coins, 2), "dos tipos stock denominaciones");
    check_int(crear_arreglo(&stock, s1, 2), "dos tipos stock 2000 unidades");
    check_int(calcular_cambio_cercano_stock_con_rango(&amount, &denom, &stock, 0, SIZE_MAX,
                                                      &covered, &answer),
              "stock >512 closest");
    check_bigint_texto(&covered, "500000", "stock >512 importe correcto");
    check_arreglo_texto(&answer, e1, 2, "stock >512 cuenta minima");
    bigint_array_free(&answer);
    bigint_array_free(&stock);
    bigint_free(&covered);

    check_int(crear_arreglo(&stock, s2, 2), "moneda mayor limitada stock");
    check_int(calcular_cambio_cercano_stock_con_rango(&amount, &denom, &stock, 0, SIZE_MAX,
                                                      &covered, &answer),
              "stock >512 mayor limitada");
    check_bigint_texto(&covered, "499985", "stock mayor limitada importe correcto");
    check_arreglo_texto(&answer, e2, 2, "stock mayor limitada cuenta minima");
    bigint_array_free(&answer);
    bigint_array_free(&stock);
    bigint_free(&covered);

    check_int(crear_arreglo(&stock, s3, 2), "moneda mayor agotada stock");
    check_int(calcular_cambio_cercano_stock_con_rango(&amount, &denom, &stock, 0, SIZE_MAX,
                                                      &covered, &answer),
              "stock >512 mayor agotada");
    check_bigint_texto(&covered, "479984", "stock mayor agotada importe correcto");
    check_arreglo_texto(&answer, e3, 2, "stock mayor agotada cuenta minima");
    bigint_array_free(&answer);
    bigint_array_free(&stock);
    bigint_free(&covered);

    bigint_array_free(&denom);
    bigint_free(&amount);
}

static void test_gcd1_bigint_cuatro_piezas(void)
{
    const char *den[] = {"800001", "700000", "100001", "1"};
    const char *stockv[] = {"100", "2", "100", "100"};
    const char *expect2[] = {"0", "2", "0", "0"};
    const char *expect3[] = {"0", "3", "0", "0"};
    const char *expect4[] = {"0", "4", "0", "0"};
    BigInt amount = {0};
    BigIntArray denom = {0}, stock = {0}, out = {0};
    check_int(crear_arreglo(&denom, den, 4), "BigInt gcd1 denom");
    check_int(bigint_init(&amount, "1400000"), "BigInt gcd1 amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "BigInt gcd1 optimum without stock");
    check_arreglo_texto(&out, expect2, 4, "BigInt gcd1 two coins, not 100000");
    bigint_array_free(&out);
    check_int(crear_arreglo(&stock, stockv, 4), "BigInt gcd1 stock");
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "BigInt gcd1 optimal with stock");
    check_arreglo_texto(&out, expect2, 4, "BigInt gcd1 stock two coins");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 2, 2, &out),
              "BigInt gcd1 range 2-2");
    check_arreglo_texto(&out, expect2, 4, "BigInt gcd1 range exact 2");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_stock_con_rango(&amount, &denom, &stock, 2, 2, &out),
              "BigInt gcd1 stock range 2-2");
    check_arreglo_texto(&out, expect2, 4, "BigInt gcd1 stock range exact");
    bigint_array_free(&out);
    bigint_array_free(&stock);
    bigint_free(&amount);
    check_int(bigint_init(&amount, "2100000"), "BigInt gcd1 amount for 3");
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 3, 3, &out),
              "BigInt gcd1 range 3-3");
    check_arreglo_texto(&out, expect3, 4, "BigInt gcd1 three 700000 coins");
    bigint_array_free(&out);
    bigint_free(&amount);
    check_int(bigint_init(&amount, "2800000"), "BigInt gcd1 amount for 4");
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 4, 4, &out),
              "BigInt gcd1 range 4-4");
    check_arreglo_texto(&out, expect4, 4, "BigInt gcd1 four 700000 coins");
    bigint_array_free(&out);
    bigint_free(&amount);
    bigint_array_free(&denom);
}

static void test_gcd1_bigint_cinco_piezas(void)
{
    /* A four-piece change cannot reach 3500000 (4*800001<3500000).
       The optimum therefore uses five coins of 700000 each. */
    const char *den[] = {"800001", "700000", "100001", "1"};
    const char *stockv[] = {"100", "5", "100", "1000000"};
    const char *expect[] = {"0", "5", "0", "0"};
    BigInt amount = {0};
    BigIntArray denom = {0}, stock = {0}, out = {0};
    check_int(crear_arreglo(&denom, den, 4), "five-piece gcd1 denom");
    check_int(bigint_init(&amount, "3500000"), "five-piece gcd1 amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "five-piece gcd1 unlimited amount");
    check_arreglo_texto(&out, expect, 4, "five-piece global minimum beats greedy");
    bigint_array_free(&out);
    check_int(crear_arreglo(&stock, stockv, 4), "five-piece stock");
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "five-piece gcd1 finite stock");
    check_arreglo_texto(&out, expect, 4, "five-piece stock exact optimum");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 0, 5, &out), "five-piece max-5");
    check_arreglo_texto(&out, expect, 4, "five-piece max bound");
    bigint_array_free(&out);
    bigint_free(&amount);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
}

static void test_gcd1_bigint_nueve_y_doce_piezas(void)
{
    const char *den[] = {"800001", "700000", "100001", "1"};
    const char *stockv[] = {"100", "12", "100", "100000"};
    const char *expected9[] = {"0", "9", "0", "0"};
    const char *expected12[] = {"0", "12", "0", "0"};
    BigInt amount = {0};
    BigIntArray denom = {0}, stock = {0}, out = {0};
    check_int(crear_arreglo(&denom, den, 4), "nine-piece denominations");
    check_int(crear_arreglo(&stock, stockv, 4), "nine-piece inventory");
    check_int(bigint_init(&amount, "6300000"), "nine-piece amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "nine-piece optimum, unlimited");
    check_arreglo_texto(&out, expected9, 4, "nine-piece minimum, unlimited");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "nine-piece optimum, stock");
    check_arreglo_texto(&out, expected9, 4, "nine-piece minimum, stock");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 9, 9, &out),
              "nine-piece exact range");
    check_arreglo_texto(&out, expected9, 4, "nine-piece exact range counts");
    bigint_array_free(&out);
    bigint_free(&amount);
    check_int(bigint_init(&amount, "8400000"), "twelve-piece amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "twelve-piece optimum, unlimited");
    check_arreglo_texto(&out, expected12, 4, "twelve-piece minimum, unlimited");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "twelve-piece optimum, stock");
    check_arreglo_texto(&out, expected12, 4, "twelve-piece minimum, stock");
    bigint_array_free(&out);
    bigint_free(&amount);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
}

static void test_gcd1_bigint_trece_y_veinte_piezas(void)
{
    /* All non-700000 denominations equal 1 modulo 100000.
       With at most twenty pieces a multiple of 100000 must use
       only 700000 pieces; this certifies both global optima. */
    const char *den[] = {"800001", "700000", "100001", "1"};
    const char *stockv[] = {"100", "20", "100", "100000"};
    const char *expected13[] = {"0", "13", "0", "0"};
    const char *expected20[] = {"0", "20", "0", "0"};
    BigInt amount = {0};
    BigIntArray denom = {0}, stock = {0}, out = {0};
    check_int(crear_arreglo(&denom, den, 4), "thirteen-piece denominations");
    check_int(crear_arreglo(&stock, stockv, 4), "thirteen-piece inventory");
    check_int(bigint_init(&amount, "9100000"), "thirteen-piece amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "thirteen-piece optimum unlimited");
    check_arreglo_texto(&out, expected13, 4, "thirteen-piece certified minimum");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "thirteen-piece optimum with stock");
    check_arreglo_texto(&out, expected13, 4, "thirteen-piece stock minimum");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 13, 13, &out),
              "thirteen-piece exact range");
    check_arreglo_texto(&out, expected13, 4, "thirteen-piece exact range counts");
    bigint_array_free(&out);
    bigint_free(&amount);
    check_int(bigint_init(&amount, "14000000"), "twenty-piece amount");
    check_int(calcular_cambio_optimo(&amount, &denom, &out), "twenty-piece optimum unlimited");
    check_arreglo_texto(&out, expected20, 4, "twenty-piece certified minimum");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_stock(&amount, &denom, &stock, &out),
              "twenty-piece optimum with stock");
    check_arreglo_texto(&out, expected20, 4, "twenty-piece stock minimum");
    bigint_array_free(&out);
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 20, 20, &out),
              "twenty-piece exact range");
    check_arreglo_texto(&out, expected20, 4, "twenty-piece exact range counts");
    bigint_array_free(&out);
    bigint_free(&amount);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
}

static void test_cercano_bigint_hasta_dos_monedas(void)
{
    const char *d[] = {"800000", "700000", "400000"};
    const char *st[] = {"0", "1", "2"};
    const char *expect[] = {"1", "0", "1"};
    const char *expectStock[] = {"0", "1", "1"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denom = {0}, stock = {0}, out = {0};
    check_int(bigint_init(&amount, "1200001"), "near two amount");
    check_int(crear_arreglo(&denom, d, 3), "near two denominations");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 0, 2, &covered, &out),
              "nearest two non-exact large amount");
    check_int(covered.digits && strcmp(covered.digits, "1200000") == 0,
              "nearest two covered 1200000");
    check_arreglo_texto(&out, expect, 3, "nearest two counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    check_int(crear_arreglo(&stock, st, 3), "near two stock");
    check_int(
        calcular_cambio_cercano_stock_con_rango(&amount, &denom, &stock, 0, 2, &covered, &out),
        "nearest two with finite stock");
    check_int(covered.digits && strcmp(covered.digits, "1100000") == 0,
              "nearest two stock covered 1100000");
    check_arreglo_texto(&out, expectStock, 3, "nearest two stock counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    bigint_free(&amount);

    {
        const char *d2[] = {"600000", "350000", "200000"};
        const char *s2[] = {"0", "1", "1"};
        const char *expect2[] = {"0", "1", "1"};
        check_int(bigint_init(&amount, "700001"), "near no double amount");
        check_int(crear_arreglo(&denom, d2, 3), "near no double denominations");
        check_int(crear_arreglo(&stock, s2, 3), "near no double stock");
        check_int(
            calcular_cambio_cercano_stock_con_rango(&amount, &denom, &stock, 0, 2, &covered, &out),
            "near no duplicate inventory");
        check_int(covered.digits && strcmp(covered.digits, "550000") == 0,
                  "near no double must cover 550000");
        check_arreglo_texto(&out, expect2, 3, "near no double counts");
        bigint_array_free(&out);
        bigint_free(&covered);
        bigint_array_free(&denom);
        bigint_array_free(&stock);
        bigint_free(&amount);
    }
    {
        const char *d3[] = {"800000", "400000", "200000"};
        const char *expect3[] = {"0", "2", "0"};
        check_int(bigint_init(&amount, "800001"), "near minimum amount");
        check_int(crear_arreglo(&denom, d3, 3), "near minimum denominations");
        check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 2, 2, &covered, &out),
                  "near exactly two required");
        check_int(covered.digits && strcmp(covered.digits, "800000") == 0,
                  "near exactly two covered");
        check_arreglo_texto(&out, expect3, 3, "near exactly two pieces");
        bigint_array_free(&out);
        bigint_free(&covered);
        bigint_array_free(&denom);
        bigint_free(&amount);
    }
}

static void test_cercano_bigint_minimo_dos_denominaciones(void)
{
    const char *d[] = {"50000", "49999"};
    const char *expect[] = {"5", "0"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denoms = {0}, out = {0};
    check_int(crear_arreglo(&denoms, d, 2), "nearest minimum types");
    check_int(bigint_init(&amount, "250001"), "nearest minimum amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denoms, 5, SIZE_MAX, &covered, &out),
              "nearest five-piece valid smaller sum");
    check_int(covered.digits && strcmp(covered.digits, "250000") == 0,
              "nearest five-piece covered");
    check_arreglo_texto(&out, expect, 2, "nearest five-piece counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    check_int(bigint_init(&amount, "200001"), "nearest impossible min amount");
    check_int(!calcular_cambio_cercano_con_rango(&amount, &denoms, 5, SIZE_MAX, &covered, &out),
              "nearest minimum impossible under five small coins");
    bigint_free(&amount);
    check_int(bigint_init(&amount, "250000"), "nearest exact min amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denoms, 5, SIZE_MAX, &covered, &out),
              "nearest five-piece exact sum");
    check_int(covered.digits && strcmp(covered.digits, "250000") == 0,
              "nearest exact five-piece covered");
    check_arreglo_texto(&out, expect, 2, "nearest exact five-piece counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&denoms);
}

static void test_nearest_minimum_small_amount_no_dense_dp(void)
{
    const char *d[] = {"2", "1"};
    const char *expected[] = {"0", "49999"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denoms = {0}, out = {0};
    check_int(crear_arreglo(&denoms, d, 2), "small minimum denominations");
    check_int(bigint_init(&amount, "49999"), "small minimum amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denoms, 49999, SIZE_MAX, &covered, &out),
              "small minimum avoids quadratic DP");
    check_int(covered.digits && strcmp(covered.digits, "49999") == 0, "small minimum coverage");
    check_arreglo_texto(&out, expected, 2, "small minimum counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&denoms);
}

static void test_nearest_minimum_many_denominations_linear_memory(void)
{
    const char *d[] = {"1", "4", "6"};
    const char *expected[] = {"49999", "0", "0"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denoms = {0}, out = {0};
    check_int(crear_arreglo(&denoms, d, 3), "many denomination minimum setup");
    check_int(bigint_init(&amount, "49999"), "many denomination minimum amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denoms, 49999, SIZE_MAX, &covered, &out),
              "many denomination minimum avoids coin-count matrix");
    check_int(covered.digits && strcmp(covered.digits, "49999") == 0,
              "many denomination minimum coverage");
    check_arreglo_texto(&out, expected, 3, "many denomination maximum-piece solution");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&denoms);
}

static void test_nearest_minimum_bounded_stock_linear_memory(void)
{
    const char *d[] = {"1", "4", "6"};
    const char *stock[] = {"50", "20", "10"};

    BigInt amount = {0}, covered = {0};
    BigIntArray denoms = {0}, limits = {0}, out = {0};
    check_int(crear_arreglo(&denoms, d, 3), "bounded minimum denominations");
    check_int(crear_arreglo(&limits, stock, 3), "bounded minimum stock");
    check_int(bigint_init(&amount, "100"), "bounded minimum amount");
    check_int(calcular_cambio_cercano_stock_con_rango(&amount, &denoms, &limits, 30, SIZE_MAX,
                                                      &covered, &out),
              "bounded minimum uses compact DP");
    check_int(covered.digits && strcmp(covered.digits, "100") == 0,
              "bounded minimum covered amount");
    if (out.len == 3 && out.items[0].digits && out.items[1].digits && out.items[2].digits)
    {
        unsigned long x = strtoul(out.items[0].digits, NULL, 10);
        unsigned long y = strtoul(out.items[1].digits, NULL, 10);
        unsigned long z = strtoul(out.items[2].digits, NULL, 10);
        check_int(x + y + z == 30 && x + 4 * y + 6 * z == 100 && x <= 50 && y <= 20 && z <= 10,
                  "bounded optimal feasible piece count");
    }
    else
        check_int(0, "bounded optimal solution present");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&limits);
    bigint_array_free(&denoms);
}

static void test_nearest_minimum_large_residue(void)
{
    const char *d[] = {"6", "10", "15"};
    const char *huge_counts[] = {"99999999999999999999999999996", "1", "1"};
    const char *tight_counts[] = {"1000000", "0", "0"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denom = {0}, out = {0};
    check_int(crear_arreglo(&denom, d, 3), "residue denominations");
    check_int(bigint_init(&amount, "600000000000000000000000000001"), "residue huge amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 1, SIZE_MAX, &covered, &out),
              "residue exact huge");
    check_bigint_texto(&covered, "600000000000000000000000000001", "residue huge coverage");
    check_arreglo_texto(&out, huge_counts, 3, "residue huge maximum pieces");
    bigint_array_free(&out);
    bigint_free(&covered);
    check_int(bigint_init(&amount, "6000001"), "residue tight amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 1000000, SIZE_MAX, &covered, &out),
              "residue tight minimum");
    check_bigint_texto(&covered, "6000000", "residue closest feasible amount");
    check_arreglo_texto(&out, tight_counts, 3, "residue tight counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    check_int(
        !calcular_cambio_cercano_con_rango(&amount, &denom, 1000001, SIZE_MAX, &covered, &out),
        "residue impossible minimum");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&denom);
}

static void test_exact_minimum_residue_and_scaled(void)
{
    const char *d[] = {"6", "10", "15"};
    const char *scaled[] = {"600000", "1000000", "1500000"};
    const char *expected[] = {"1000000", "0", "0"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denom = {0}, out = {0};
    check_int(crear_arreglo(&denom, d, 3), "exact residue denominations");
    check_int(bigint_init(&amount, "6000000"), "exact residue amount");
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 1000000, SIZE_MAX, &out),
              "exact large minimum feasible");
    check_arreglo_texto(&out, expected, 3, "exact residue counts");
    bigint_array_free(&out);
    check_int(bigint_init(&amount, "6000001"), "exact residue nonrepresentable minimum");
    check_int(!calcular_cambio_optimo_con_rango(&amount, &denom, 1000000, SIZE_MAX, &out),
              "exact must not return a smaller amount");
    bigint_array_free(&out);
    bigint_array_free(&denom);
    check_int(crear_arreglo(&denom, scaled, 3), "scaled residue denominations");
    check_int(bigint_init(&amount, "600000000001"), "scaled nearest amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 1000000, SIZE_MAX, &covered, &out),
              "scaled nearest large minimum feasible");
    check_bigint_texto(&covered, "600000000000", "scaled covered amount");
    check_arreglo_texto(&out, expected, 3, "scaled counts");
    bigint_array_free(&out);
    bigint_free(&covered);
    check_int(!calcular_cambio_optimo_con_rango(&amount, &denom, 1000000, SIZE_MAX, &out),
              "scaled exact rejects remainder");
    check_int(bigint_init(&amount, "600000000000"), "scaled exact amount");
    check_int(calcular_cambio_optimo_con_rango(&amount, &denom, 1000000, SIZE_MAX, &out),
              "scaled exact large minimum feasible");
    check_arreglo_texto(&out, expected, 3, "scaled exact counts");
    bigint_array_free(&out);
    bigint_array_free(&denom);
    bigint_free(&amount);
}

static void test_nearest_minimum_prefers_fewest_feasible(void)
{
    const char *d[] = {"1", "4", "6"};
    const char *expected[] = {"0", "0", "2"};
    BigInt amount = {0}, covered = {0};
    BigIntArray denom = {0}, out = {0};
    check_int(crear_arreglo(&denom, d, 3), "minimum tie denominations");
    check_int(bigint_init(&amount, "12"), "minimum tie amount");
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 1, SIZE_MAX, &covered, &out),
              "minimum tie closest");
    check_arreglo_texto(&out, expected, 3, "minimum tie uses two not twelve");
    bigint_array_free(&out);
    bigint_free(&covered);
    check_int(calcular_cambio_cercano_con_rango(&amount, &denom, 3, SIZE_MAX, &covered, &out),
              "minimum tie constrained");
    check_bigint_texto(&covered, "12", "minimum tie coverage");
    if (out.len == 3 && out.items[0].digits && out.items[1].digits && out.items[2].digits)
        check_int(strtoul(out.items[0].digits, NULL, 10) + strtoul(out.items[1].digits, NULL, 10) +
                          strtoul(out.items[2].digits, NULL, 10) ==
                      3,
                  "minimum tie chooses three");
    else
        check_int(0, "minimum tie solution present");
    bigint_array_free(&out);
    bigint_free(&covered);
    bigint_free(&amount);
    bigint_array_free(&denom);
}

static void test_bigint_destination_contract(void)
{
    BigInt a = {0}, b = {0}, q = {0}, r = {0};
    check_int(bigint_init(&a, "99999999999999999999"), "init a");
    check_int(bigint_init(&b, "99999999999999999999"), "init b");
    check_int(bigint_init(&q, "777"), "init q");
    check_int(bigint_init(&r, "888"), "init r");
    check_int(!bigint_divmod(&a, &b, &q, &q), "reject identical division destinations");
    check_int(q.digits && strcmp(q.digits, "777") == 0, "rejected division preserves output");
    check_int(bigint_multiply(&a, &b, &a), "multiply with aliased destination");
    check_int(a.digits && strcmp(a.digits, "9999999999999999999800000000000000000001") == 0,
              "long carry chain and aliasing");
    check_int(bigint_divmod(&a, &b, &a, &r), "divide with aliased input");
    check_int(a.digits && strcmp(a.digits, "99999999999999999999") == 0, "aliased quotient");
    check_int(r.digits && strcmp(r.digits, "0") == 0, "aliased division remainder");
    bigint_free(&a);
    bigint_free(&b);
    bigint_free(&q);
    bigint_free(&r);
}

static void test_bigint_array_transaction_contract(void)
{
    BigIntArray array = {0};
    const char *initial[] = {"12345678901234567890", "42"};
    const char *grown[] = {"12345678901234567890", "42", "0", "0"};
    check_int(crear_arreglo(&array, initial, 2), "transactional array setup");
    if (array.len != 2 || !array.items)
    {
        bigint_array_free(&array);
        return;
    }
    char *owned = array.items[0].digits;
    check_int(!bigint_array_create(&array, SIZE_MAX), "reject oversized replacement");
    check_arreglo_texto(&array, initial, 2, "oversized create preserves original");
    check_int(!bigint_array_resize(&array, SIZE_MAX), "reject oversized growth");
    check_arreglo_texto(&array, initial, 2, "oversized resize preserves original");
    check_int(!bigint_array_create(&array, 0), "reject zero-length create");
    check_int(bigint_array_resize(&array, 4), "grow array");
    check_arreglo_texto(&array, grown, 4, "growth initializes only new items");
    if (array.len == 4 && array.items)
        check_int(array.items[0].digits == owned, "growth transfers existing ownership");
    check_int(bigint_array_resize(&array, 1), "shrink array");
    check_int(array.len == 1 && array.items[0].digits == owned,
              "shrink preserves retained ownership");
    check_int(bigint_array_resize(&array, 0), "shrink to zero");
    check_int(array.len == 0, "empty initialized vector");
    check_int(bigint_array_resize(&array, 2), "regrow empty vector");
    const char *zeroes[] = {"0", "0"};
    check_arreglo_texto(&array, zeroes, 2, "discarded slots do not retain freed pointers");
    bigint_array_free(&array);
}

static void test_bigint_invalid_representation(void)
{
    BigInt valid = {0}, out = {0}, rem = {0};
    check_int(bigint_init(&valid, "42"), "valid operand");
    check_int(bigint_init(&out, "777"), "sentinel output");
    check_int(bigint_init(&rem, "888"), "sentinel remainder");
    const char *invalid[] = {"", "x", "00", "-1", "1x", "\xff"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        BigInt malformed = {(char *)invalid[i]};
        check_int(!bigint_set(&out, &malformed), "reject malformed copy");
        check_int(!bigint_add(&valid, &malformed, &out), "reject malformed add");
        check_int(!bigint_subtract(&valid, &malformed, &out), "reject malformed subtract");
        check_int(!bigint_multiply(&valid, &malformed, &out), "reject malformed multiply");
        check_int(!bigint_divmod(&valid, &malformed, &out, &rem), "reject malformed divisor");
        check_int(strcmp(out.digits, "777") == 0 && strcmp(rem.digits, "888") == 0,
                  "invalid operands preserve destinations");
    }
    check_int(!bigint_init(&out, "\xff"), "reject non-ASCII input");
    BigIntArray fresh = {0};
    check_int(bigint_array_resize(&fresh, 0), "zero-initialized empty resize");
    check_int(bigint_array_resize(&fresh, 3), "grow zero-initialized array");
    check_int(fresh.len == 3 && fresh.items && strcmp(fresh.items[2].digits, "0") == 0,
              "fresh array initialized to zero");
    bigint_array_free(&fresh);
    bigint_free(&valid);
    bigint_free(&out);
    bigint_free(&rem);
}

static void test_bigint_word_division(void)
{
    BigInt a = {0}, b = {0}, q = {0}, r = {0}, expected = {0};
    char huge[10001], ones[10001];
    memset(huge, '9', 10000);
    memset(ones, '1', 10000);
    huge[10000] = ones[10000] = '\0';
    check_int(bigint_init(&a, huge) && bigint_init(&b, "9"), "word division setup");
    check_int(bigint_divmod(&a, &b, &q, &r), "10000-digit division by nine");
    check_int(q.digits && strcmp(q.digits, ones) == 0 && r.digits && strcmp(r.digits, "0") == 0,
              "linear division exact result");

    check_int(bigint_init(&expected, "123456789012345678901234567890"), "expected quotient");
    const char *divisors[] = {"1", "4294967295", "4294967296"};
    const char *remainders[] = {"0", "4294967294", "4294967295"};
    for (size_t i = 0; i < 3; ++i)
    {
        check_int(bigint_init(&b, divisors[i]) && bigint_init(&r, remainders[i]),
                  "word boundary setup");
        check_int(bigint_multiply(&expected, &b, &a) && bigint_add(&a, &r, &a),
                  "construct exact dividend");
        check_int(bigint_divmod(&a, &b, &a, &b), "division aliases both inputs");
        check_int(a.digits && strcmp(a.digits, expected.digits) == 0 && b.digits &&
                      strcmp(b.digits, remainders[i]) == 0,
                  "word boundary quotient and remainder");
    }

    bigint_free(&a);
    bigint_free(&b);
    bigint_free(&q);
    bigint_free(&r);
    bigint_free(&expected);
}

static void test_bigint_general_division_buffers(void)
{
    BigInt divisor = {0}, expected = {0}, dividend = {0};
    BigInt rest = {0}, one = {0}, q = {0}, r = {0};
    char divisor_text[129], quotient_text[301];
    memset(divisor_text, '9', 128);
    divisor_text[128] = '\0';
    for (size_t i = 0; i < 300; ++i)
        quotient_text[i] = (char)('0' + (i % 9) + 1);
    quotient_text[300] = '\0';

    check_int(bigint_init(&divisor, divisor_text) && bigint_init(&expected, quotient_text) &&
                  bigint_init(&one, "1"),
              "general division operand setup");
    check_int(bigint_subtract(&divisor, &one, &rest), "maximum remainder");
    check_int(bigint_multiply(&divisor, &expected, &dividend) &&
                  bigint_add(&dividend, &rest, &dividend),
              "construct general dividend");
    check_int(bigint_divmod(&dividend, &divisor, &q, &r), "general division buffers");
    check_int(q.digits && r.digits && strcmp(q.digits, expected.digits) == 0 &&
                  strcmp(r.digits, rest.digits) == 0,
              "general exact quotient and remainder");

    check_int(bigint_divmod(&rest, &divisor, &q, &r), "dividend below divisor");
    check_int(bigint_is_zero(&q) && r.digits && strcmp(r.digits, rest.digits) == 0,
              "below divisor result");
    check_int(bigint_divmod(&divisor, &divisor, &q, &r), "equal general operands");
    check_int(q.digits && strcmp(q.digits, "1") == 0 && bigint_is_zero(&r),
              "equal operands result");

    /* Swapped output aliases must not overwrite an unread operand. */
    check_int(bigint_divmod(&dividend, &divisor, &divisor, &dividend), "general swapped aliases");
    check_int(divisor.digits && dividend.digits && strcmp(divisor.digits, expected.digits) == 0 &&
                  strcmp(dividend.digits, rest.digits) == 0,
              "swapped aliases exact");

    bigint_free(&divisor);
    bigint_free(&expected);
    bigint_free(&dividend);
    bigint_free(&rest);
    bigint_free(&one);
    bigint_free(&q);
    bigint_free(&r);
}

int main(void)
{
    test_bigint_general_division_buffers();
    test_bigint_word_division();
    test_bigint_invalid_representation();
    test_bigint_array_transaction_contract();
    test_bigint_destination_contract();
    test_nearest_minimum_prefers_fewest_feasible();
    test_exact_minimum_residue_and_scaled();
    test_nearest_minimum_large_residue();
    test_nearest_minimum_bounded_stock_linear_memory();
    test_nearest_minimum_many_denominations_linear_memory();
    test_nearest_minimum_small_amount_no_dense_dp();
    test_cercano_bigint_minimo_dos_denominaciones();
    test_cercano_bigint_hasta_dos_monedas();
    test_gcd1_bigint_trece_y_veinte_piezas();
    test_gcd1_bigint_nueve_y_doce_piezas();
    test_gcd1_bigint_cinco_piezas();
    test_gcd1_bigint_cuatro_piezas();
    test_cercano_bigint_dos_tipos_stock_mas_512();
    test_cercano_bigint_dos_tipos();
    test_cercano_bigint_un_tipo();
    test_bigint_rango_exacto_un_tipo();
    test_bigint_basico();
    test_cambio_no_canonico_ilimitado();
    test_cambio_no_canonico_con_stock();
    test_sin_solucion_con_stock();
    test_cambio_cercano_con_rango_ilimitado();
    test_cambio_cercano_con_rango_stock();
    test_cambio_exacto_con_rango_ilimitado();
    test_cambio_exacto_con_rango_stock();
    test_limite_monedas_ilimitado();
    test_limite_monedas_stock_sin_solucion();
    test_cambio_cero_con_rango();

    /* if: comprueba fallos != 0 antes de ejecutar esta rama. */
    if (fallos != 0)
    {
        printf("%d prueba(s) fallaron.\n", fallos);
        return 1;
    }

    printf("Todas las pruebas pasaron.\n");
    return 0;
}
