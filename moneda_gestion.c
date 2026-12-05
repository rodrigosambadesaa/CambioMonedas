#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif

#if !defined(_WIN32)
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#ifndef _WIN32
#include <sys/stat.h>
#endif
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <errno.h>
#endif
#include "moneda_gestion.h"

#define MAX_TOKEN 256
#define MAX_DENOMINACIONES 64
#define MAX_LINEA_STOCK 256
#define MAX_LINEAS_STOCK 512

/* Cooperating C/C++/C# writers lock the same sidecar file, never stock.txt:
 * an atomic rename replaces stock.txt's inode but leaves this lock stable.
 */
typedef struct StockWriteLock
{
#ifdef _WIN32
    HANDLE handle;
#else
    int fd;
#endif
} StockWriteLock;

static int acquire_stock_write_lock(StockWriteLock *lock)
{
#ifdef _WIN32
    lock->handle = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 200; ++attempt)
    {
        lock->handle = CreateFileA("stock.txt.lock", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                                   OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (lock->handle != INVALID_HANDLE_VALUE)
            return 1;
        Sleep(10);
    }
#else
    lock->fd = open("stock.txt.lock", O_CREAT | O_RDWR, 0600);
    if (lock->fd < 0)
        return 0;
    for (int attempt = 0; attempt < 200; ++attempt)
    {
        if (flock(lock->fd, LOCK_EX | LOCK_NB) == 0)
            return 1;
        if (errno != EWOULDBLOCK && errno != EAGAIN)
            break;
        struct timespec pause_time = {0, 10000000L};
        nanosleep(&pause_time, NULL);
    }
    close(lock->fd);
    lock->fd = -1;
#endif
    return 0;
}

static void release_stock_write_lock(StockWriteLock *lock)
{
#ifdef _WIN32
    if (lock->handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(lock->handle);
        lock->handle = INVALID_HANDLE_VALUE;
    }
#else
    if (lock->fd >= 0)
    {
        flock(lock->fd, LOCK_UN);
        close(lock->fd);
        lock->fd = -1;
    }
#endif
}

/* es_texto_bigint_valido: Funcion auxiliar que verifica si un string es un numero grande valido. */
/* funcion es_texto_bigint_valido: contiene la logica principal de esta operacion. */
static int es_texto_bigint_valido(const char *texto)
{
    size_t i;

    /* if: comprueba texto == NULL || *texto == '\0' antes de ejecutar esta rama. */
    if (texto == NULL || *texto == '\0')
        return 0;

    /* for: itera segun i = 0; texto[i] != '\0'; i++ para recorrer el bloque. */
    for (i = 0; texto[i] != '\0'; i++)
    {
        /* if: comprueba texto[i] < '0' || texto[i] > '9' antes de ejecutar esta rama. */
        if (texto[i] < '0' || texto[i] > '9')
            return 0;
    }

    return 1;
}

/* duplicar_cadena: Asigna memoria y copia el contenido de una cadena en ella. */
/* funcion duplicar_cadena: contiene la logica principal de esta operacion. */
static char *duplicar_cadena(const char *texto)
{
    size_t len;
    char *copia;

    /* if: comprueba texto == NULL antes de ejecutar esta rama. */
    if (texto == NULL)
        return NULL;

    len = strlen(texto) + 1;
    copia = (char *)malloc(len);
    /* if: comprueba copia == NULL antes de ejecutar esta rama. */
    if (copia == NULL)
        return NULL;

    memcpy(copia, texto, len);
    return copia;
}

/* recortar_fin_linea: Elimina saltos de linea CR o LF al final del string. */
/* funcion recortar_fin_linea: contiene la logica principal de esta operacion. */
static void recortar_fin_linea(char *texto)
{
    /* if: comprueba texto == NULL antes de ejecutar esta rama. */
    if (texto == NULL)
        return;

    texto[strcspn(texto, "\r\n")] = '\0';
}

/* cargar_datos_moneda: Nucleo lector para monedas y stock. */
/* funcion cargar_datos_moneda: contiene la logica principal de esta operacion. */
static int cargar_datos_moneda(const char *archivo, const char *nombreMoneda,
                               int convertirMenosUnoACero, BigIntArray *resultado)
{
    FILE *fp;
    char token[MAX_TOKEN];
    char valores[MAX_DENOMINACIONES][MAX_TOKEN];
    size_t cantidad = 0;
    int enSeccion = 0;

    /* if: comprueba archivo == NULL || nombreMoneda == NULL || *nombreMoneda == '\0' || r... antes de ejecutar esta rama. */
    if (archivo == NULL || nombreMoneda == NULL || *nombreMoneda == '\0' || resultado == NULL)
        return 0;

    fp = fopen(archivo, "r");
#ifdef _WIN32
    /* An atomic replacement may briefly deny readers without SHARE_DELETE.
     * Retry the complete open; never retry a completed inventory transaction.
     */
    if (!fp && convertirMenosUnoACero && strcmp(archivo, "stock.txt") == 0)
    {
        for (int attempt = 0; attempt < 200 && !fp; ++attempt)
        {
            Sleep(10);
            fp = fopen(archivo, "r");
        }
    }
#endif
    /* if: comprueba fp == NULL antes de ejecutar esta rama. */
    if (fp == NULL)
        return 0;

    /* Bucle principal: va extrayendo palabras (tokens) limitadas a 255 caracteres separados por espacios o saltos de linea. */
    /* while: repite el bloque mientras se cumpla fscanf(fp, "%255s", token) == 1. */
    while (fscanf(fp, "%255s", token) == 1)
    {
        /* Si aun no hemos encontrado la declaracion de la moneda que buscamos... */
        /* if: comprueba !enSeccion antes de ejecutar esta rama. */
        if (!enSeccion)
        {
            /* if: comprueba strcmp(token, nombreMoneda) == 0 antes de ejecutar esta rama. */
            if (strcmp(token, nombreMoneda) == 0)
                enSeccion = 1;
            continue;
        }

        /* if: comprueba convertirMenosUnoACero && strcmp(token, "-1") == 0 antes de ejecutar esta rama. */
        if (convertirMenosUnoACero && strcmp(token, "-1") == 0)
            strcpy(token, "0");

        /* if: comprueba !es_texto_bigint_valido(token) antes de ejecutar esta rama. */
        if (!es_texto_bigint_valido(token))
            break;

        /* if: comprueba cantidad >= MAX_DENOMINACIONES antes de ejecutar esta rama. */
        if (cantidad >= MAX_DENOMINACIONES)
            break;

        strcpy(valores[cantidad], token);
        cantidad++;
    }

    fclose(fp);

    /* if: comprueba !enSeccion || cantidad == 0 antes de ejecutar esta rama. */
    if (!enSeccion || cantidad == 0)
        return 0;

    /* if: comprueba !bigint_array_create(resultado, cantidad) antes de ejecutar esta rama. */
    if (!bigint_array_create(resultado, cantidad))
        return 0;

    /* for: itera segun size_t i = 0; i < cantidad; i++ para recorrer el bloque. */
    for (size_t i = 0; i < cantidad; i++)
    {
        BigInt tmp = {0};
        /* Intenta inicializar tmp con los digitos guardados en valores[i]. Si falla la reserva dentro de init... */
        /* if: comprueba !bigint_init(&tmp, valores[i]) antes de ejecutar esta rama. */
        if (!bigint_init(&tmp, valores[i]))
        {
            bigint_array_free(resultado);
            return 0;
        }
        /* Asigna la estructura tmp recien creada al indice 'i' del array destino 'resultado'. Si falla... */
        /* if: comprueba !bigint_array_set(resultado, i, &tmp) antes de ejecutar esta rama. */
        if (!bigint_array_set(resultado, i, &tmp))
        {
            bigint_free(&tmp);
            bigint_array_free(resultado);
            return 0;
        }
        bigint_free(&tmp);
    }

    return 1;
}

/* cargar_denominaciones_moneda: Wrapper que delega en cargar_datos_moneda apuntando a "monedas.txt". */
/* funcion cargar_denominaciones_moneda: contiene la logica principal de esta operacion. */
int cargar_denominaciones_moneda(const char *nombreMoneda, BigIntArray *resultado)
{
    return cargar_datos_moneda("monedas.txt", nombreMoneda, 0, resultado);
}

/* cargar_stock_moneda: Wrapper que delega en cargar_datos_moneda apuntando a "stock.txt". */
/* funcion cargar_stock_moneda: contiene la logica principal de esta operacion. */
int cargar_stock_moneda(const char *nombreMoneda, BigIntArray *resultado)
{
    return cargar_datos_moneda("stock.txt", nombreMoneda, 1, resultado);
}

/* actualizar_stock_moneda: Funcion que reescribe stock.txt mediante temporal para evitar corrupcion parcial.
Explicación del algoritmo: Se lee todo el archivo stock.txt en memoria, se busca la moneda a actualizar, se reemplazan sus lineas de stock por las nuevas, y luego se escribe todo en un archivo temporal. Finalmente, se renombra el temporal al original. */
/* funcion actualizar_stock_moneda: contiene la logica principal de esta operacion. */
static int actualizar_stock_bajo_bloqueo(const char *nombreMoneda, const BigIntArray *stock)
{
    BigIntArray denominaciones = {0};
    FILE *archivoLectura;
    FILE *archivoTemporal = NULL;
    char *lineas[MAX_LINEAS_STOCK];
    char buffer[MAX_LINEA_STOCK];
    char comparable[MAX_LINEA_STOCK];
    const char *rutaStock = "stock.txt";
    char rutaTemporal[1024] = {0};
    size_t i;
    size_t totalLineas = 0;
    int ok = 1;
    int actualizado = 0;

    /* if: comprueba nombreMoneda == NULL || *nombreMoneda == '\0' || antes de ejecutar esta rama. */
    if (nombreMoneda == NULL || *nombreMoneda == '\0' || stock == NULL || stock->items == NULL ||
        stock->len == 0)
        return 0;

    if (!cargar_denominaciones_moneda(nombreMoneda, &denominaciones))
        return 0;
    int expected = validar_vectores_moneda(&denominaciones, stock);
    bigint_array_free(&denominaciones);
    if (!expected)
        return 0;

    archivoLectura = fopen(rutaStock, "r");
    if (archivoLectura == NULL)
    {
        return 0;
    }

    /* for: itera segun i = 0; i < MAX_LINEAS_STOCK; i++ para recorrer el bloque. */
    for (i = 0; i < MAX_LINEAS_STOCK; i++)
        lineas[i] = NULL;

    /* Bucle principal de lectura: carga todo el archivo stock.txt en la matriz dinamica 'lineas'. */
    /* while: repite el bloque mientras se cumpla fgets(buffer, sizeof(buffer), archivoLectura) != NULL. */
    while (fgets(buffer, sizeof(buffer), archivoLectura) != NULL)
    {
        size_t len = strlen(buffer);

        /* Limita la lectura a MAX_LINEAS_STOCK para evitar buffer overflow en el arreglo 'lineas'. */
        /* if: comprueba totalLineas >= MAX_LINEAS_STOCK antes de ejecutar esta rama. */
        if (totalLineas >= MAX_LINEAS_STOCK)
        {
            ok = 0;
            break;
        }

        /* Si la linea es demasiado larga, fgets no habra incluido un salto de linea al final (salvo EOF). */
        /* if: comprueba len > 0 && buffer[len - 1] != '\n' && !feof(archivoLectura) antes de ejecutar esta rama. */
        if (len > 0 && buffer[len - 1] != '\n' && !feof(archivoLectura))
        {
            ok = 0;
            break;
        }

        lineas[totalLineas] = duplicar_cadena(buffer);
        /* Verifica que malloc no haya fallado durante 'duplicar_cadena'. */
        /* if: comprueba lineas[totalLineas] == NULL antes de ejecutar esta rama. */
        if (lineas[totalLineas] == NULL)
        {
            ok = 0;
            break;
        }
        totalLineas++;
    }

    if (ferror(archivoLectura))
        ok = 0;

    /* Fase de modificación: busca y altera las lineas del stock de la moneda si no hubo errores previos. */
    /* if: comprueba ok antes de ejecutar esta rama. */
    if (ok)
    {
        /* for: itera segun size_t linea = 0; linea < totalLineas && !actualizado; linea++ para recorrer el bloque. */
        for (size_t linea = 0; linea < totalLineas && !actualizado; linea++)
        {
            // Compara la linea actual con el nombre de la moneda que queremos actualizar. Si no coincide, continua al siguiente ciclo.
            /* if: comprueba lineas[linea] == NULL antes de ejecutar esta rama. */
            if (lineas[linea] == NULL)
            {
                ok = 0;
                break;
            }

            strncpy(comparable, lineas[linea], sizeof(comparable) - 1);
            comparable[sizeof(comparable) - 1] = '\0';
            recortar_fin_linea(comparable);

            // Si la linea no coincide con el nombre de la moneda que queremos actualizar, continua al siguiente ciclo.
            /* if: comprueba strcmp(comparable, nombreMoneda) != 0 antes de ejecutar esta rama. */
            if (strcmp(comparable, nombreMoneda) != 0)
                continue;

            /* Verificamos que queden suficientes lineas debajo de la etiqueta para reemplazar todo el stock sin pasarnos. */
            /* if: comprueba stock->len > totalLineas - (linea + 1) antes de ejecutar esta rama. */
            if (stock->len > totalLineas - (linea + 1))
            {
                ok = 0;
                break;
            }

            // Reemplaza las lineas de stock con los nuevos valores del arreglo 'stock'.
            /* for: itera segun i = 0; i < stock->len; i++ para recorrer el bloque. */
            for (i = 0; i < stock->len; i++)
            {
                size_t objetivo = linea + 1 + i;
                char nuevaLinea[MAX_LINEA_STOCK];

                /* Reject truncation of arbitrary-precision stock values. */
                if (!stock->items[i].digits ||
                    strlen(stock->items[i].digits) + 2 >= sizeof(nuevaLinea))
                {
                    ok = 0;
                    break;
                }

                /* if: comprueba bigint_is_zero(&stock->items[i]) antes de ejecutar esta rama. */
                if (bigint_is_zero(&stock->items[i]))
                    snprintf(nuevaLinea, sizeof(nuevaLinea), "-1\n");
                else
                    snprintf(nuevaLinea, sizeof(nuevaLinea), "%s\n", stock->items[i].digits);

                free(lineas[objetivo]);
                lineas[objetivo] = duplicar_cadena(nuevaLinea);
                /* Si no habia memoria para crear esta nueva linea... */
                /* if: comprueba lineas[objetivo] == NULL antes de ejecutar esta rama. */
                if (lineas[objetivo] == NULL)
                {
                    ok = 0;
                    break;
                }
            }

            /* if: comprueba ok antes de ejecutar esta rama. */
            if (ok)
                actualizado = 1;
        }
    }

    /* Fase de aborto o limpieza temprana. */
    /* if: comprueba !ok || !actualizado antes de ejecutar esta rama. */
    if (!ok || !actualizado)
    {
        /* for: itera segun i = 0; i < totalLineas; i++ para recorrer el bloque. */
        for (i = 0; i < totalLineas; i++)
            free(lineas[i]);
        fclose(archivoLectura);
        return 0;
    }

    fclose(archivoLectura);
    archivoLectura = NULL;

#ifdef _WIN32
    /* Same-directory unique staging prevents collisions and symlink clobbering. */
    if (GetTempFileNameA(".", "stk", 0, rutaTemporal) == 0)
        ok = 0;
    if (ok)
        archivoTemporal = fopen(rutaTemporal, "w");
#else
    snprintf(rutaTemporal, sizeof(rutaTemporal), "stock.txt.tmp.XXXXXX");
    int stage_fd = mkstemp(rutaTemporal);
    if (stage_fd >= 0)
    {
        archivoTemporal = fdopen(stage_fd, "w");
        if (!archivoTemporal)
            close(stage_fd);
    }
#endif
    if (!archivoTemporal)
        ok = 0;

    /* for: itera segun i = 0; ok && i < totalLineas; i++ para recorrer el bloque. */
    for (i = 0; ok && i < totalLineas; i++)
    {
        /* Escribe secuencialmente la linea en el archivo temporal. */
        /* if: comprueba fputs(lineas[i], archivoTemporal) == EOF antes de ejecutar esta rama. */
        if (fputs(lineas[i], archivoTemporal) == EOF)
        {
            ok = 0;
        }
    }

    /* Asegura que todos los datos se escribieron correctamente en el archivo temporal.
       Explicacion logica: fflush devuelve 0 si todo fue bien, y un valor distinto de cero si hubo error; la variable ok se niega para marcar fallo. Por eso se niega el resultado para marcar error.
       Por eso se niega el resultado para marcar error.
    */
    /* if: comprueba ok && fflush(archivoTemporal) != 0 antes de ejecutar esta rama. */
    if (ok && fflush(archivoTemporal) != 0)
        ok = 0;

    /* Cierra el archivo temporal y marca error si hubo fallo. Explicacion logica: fclose devuelve 0 si todo fue bien, y un valor distinto de cero si hubo error; la variable ok se niega para marcar fallo. Por eso se niega el resultado para marcar error. */
    /* if: comprueba archivoTemporal != NULL && fclose(archivoTemporal) != 0 antes de ejecutar esta rama. */
    if (archivoTemporal != NULL && fclose(archivoTemporal) != 0)
        ok = 0;
    archivoTemporal = NULL;

    if (ok)
    {
#ifdef _WIN32
        /* Never remove the destination first. Retain it on any failed swap. */
        int swapped = 0;
        for (int attempt = 0; attempt < 200; ++attempt)
        {
            if (MoveFileExA(rutaTemporal, rutaStock,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            {
                swapped = 1;
                break;
            }
            DWORD error = GetLastError();
            if (error != ERROR_SHARING_VIOLATION && error != ERROR_ACCESS_DENIED &&
                error != ERROR_LOCK_VIOLATION)
                break;
            Sleep(10);
        }
        if (!swapped)
            ok = 0;
#else
        /* POSIX rename atomically replaces the stock under the sidecar lock. */
        if (rename(rutaTemporal, rutaStock) != 0)
            ok = 0;
#endif
    }

    /* if: comprueba !ok antes de ejecutar esta rama. */
    if (!ok && rutaTemporal[0])
        remove(rutaTemporal);

    /* for: itera segun i = 0; i < totalLineas; i++ para recorrer el bloque. */
    for (i = 0; i < totalLineas; i++)
        free(lineas[i]);

    /* if: comprueba archivoLectura != NULL antes de ejecutar esta rama. */
    if (archivoLectura != NULL)
        fclose(archivoLectura);
    /* if: comprueba archivoTemporal != NULL antes de ejecutar esta rama. */
    if (archivoTemporal != NULL)
        fclose(archivoTemporal);

    return (ok && actualizado) ? 1 : 0;
}

/* Whole-vector replacement remains available to callers that intentionally
 * replace a snapshot. All read-modify-write operations must use the
 * transactional APIs below so they do not overwrite another writer's change.
 */
int actualizar_stock_moneda(const char *nombreMoneda, const BigIntArray *stock)
{
    StockWriteLock lock;
    if (!acquire_stock_write_lock(&lock))
        return 0;
    int ok = actualizar_stock_bajo_bloqueo(nombreMoneda, stock);
    release_stock_write_lock(&lock);
    return ok;
}

int ajustar_stock_moneda_transaccional(const char *nombreMoneda, size_t indice, const BigInt *delta,
                                       int esSuma, BigIntArray *stock_actualizado)
{
    StockWriteLock lock;
    BigIntArray denom = {0}, stock = {0};
    BigInt nuevo = {0};
    int ok = 0;

    if (!nombreMoneda || !*nombreMoneda || !delta || !es_texto_bigint_valido(delta->digits) ||
        !stock_actualizado)
        return 0;
    if (!acquire_stock_write_lock(&lock))
        return 0;

    /* Load AFTER acquiring the interprocess lock and keep it through the
       final atomic rename. No other cooperating writer can change this
       inventory between the arithmetic and publication. */
    if (!cargar_denominaciones_moneda(nombreMoneda, &denom) ||
        !cargar_stock_moneda(nombreMoneda, &stock) || !validar_vectores_moneda(&denom, &stock) ||
        indice >= stock.len)
        goto cleanup;

    if (esSuma)
        ok = bigint_add(&stock.items[indice], delta, &nuevo);
    else
        ok = bigint_subtract(&stock.items[indice], delta, &nuevo);
    if (!ok || !bigint_array_set(&stock, indice, &nuevo))
    {
        ok = 0;
        goto cleanup;
    }

    ok = actualizar_stock_bajo_bloqueo(nombreMoneda, &stock);
    if (ok)
    {
        /* Transfer ownership only after durable publication succeeds. */
        bigint_array_free(stock_actualizado);
        *stock_actualizado = stock;
        stock = (BigIntArray){0};
    }

cleanup:
    bigint_free(&nuevo);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    release_stock_write_lock(&lock);
    return ok;
}

/* Validate count vectors and compute their exact monetary value. The
 * denominator snapshot belongs to the lock-held transaction, not the UI.
 */
static int valor_vector(const BigIntArray *denom, const BigIntArray *counts, BigInt *total)
{
    if (!denom || !counts || !counts->items || denom->len != counts->len ||
        !bigint_init(total, "0"))
        return 0;
    for (size_t i = 0; i < denom->len; ++i)
    {
        BigInt partial = {0}, next = {0};
        int ok = es_texto_bigint_valido(counts->items[i].digits) &&
                 bigint_multiply(&denom->items[i], &counts->items[i], &partial) &&
                 bigint_add(total, &partial, &next);
        bigint_free(&partial);
        if (!ok)
        {
            bigint_free(&next);
            return 0;
        }
        bigint_free(total);
        *total = next;
    }
    return 1;
}

/* One implementation for consumption and value-preserving exchange.
 * The received vector is optional only for consumption. All changes remain
 * private until the complete updated stock has been successfully published.
 */
static int modificar_vectores_bajo_transaccion(const char *nombreMoneda,
                                               const BigIntArray *recibidas,
                                               const BigIntArray *entregadas,
                                               BigIntArray *stock_actualizado)
{
    StockWriteLock lock;
    BigIntArray denom = {0}, stock = {0};
    BigInt incoming = {0}, outgoing = {0};
    int ok = 0;

    if (!nombreMoneda || !*nombreMoneda || !entregadas || !stock_actualizado ||
        !acquire_stock_write_lock(&lock))
        return 0;

    if (!cargar_denominaciones_moneda(nombreMoneda, &denom) ||
        !cargar_stock_moneda(nombreMoneda, &stock) || !validar_vectores_moneda(&denom, &stock) ||
        !valor_vector(&denom, entregadas, &outgoing))
        goto cleanup;

    if (recibidas &&
        (!valor_vector(&denom, recibidas, &incoming) || bigint_compare(&incoming, &outgoing) != 0))
        goto cleanup;

    for (size_t i = 0; i < stock.len; ++i)
    {
        BigInt available = {0}, remaining = {0};
        int valid = recibidas ? bigint_add(&stock.items[i], &recibidas->items[i], &available)
                              : bigint_init(&available, stock.items[i].digits);
        if (valid)
            valid = bigint_subtract(&available, &entregadas->items[i], &remaining) &&
                    bigint_array_set(&stock, i, &remaining);
        bigint_free(&available);
        bigint_free(&remaining);
        if (!valid)
            goto cleanup;
    }

    ok = actualizar_stock_bajo_bloqueo(nombreMoneda, &stock);
    if (ok)
    {
        bigint_array_free(stock_actualizado);
        *stock_actualizado = stock;
        stock = (BigIntArray){0};
    }

cleanup:
    bigint_free(&incoming);
    bigint_free(&outgoing);
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    release_stock_write_lock(&lock);
    return ok;
}

int consumir_stock_moneda_transaccional(const char *nombreMoneda, const BigIntArray *consumo,
                                        BigIntArray *stock_actualizado)
{
    return modificar_vectores_bajo_transaccion(nombreMoneda, NULL, consumo, stock_actualizado);
}

int intercambiar_stock_moneda_transaccional(const char *nombreMoneda, const BigIntArray *recibidas,
                                            const BigIntArray *entregadas,
                                            BigIntArray *stock_actualizado)
{
    if (!recibidas)
        return 0;
    return modificar_vectores_bajo_transaccion(nombreMoneda, recibidas, entregadas,
                                               stock_actualizado);
}

/* Batch administration: the entire vector commits or none of it does.
 * Unlike a specific exchange, additions need not preserve monetary value.
 */
int ajustar_stock_lote_transaccional(const char *nombreMoneda, const BigIntArray *deltas,
                                     int esSuma, BigIntArray *stock_actualizado)
{
    if (!esSuma)
        return consumir_stock_moneda_transaccional(nombreMoneda, deltas, stock_actualizado);

    StockWriteLock lock;
    BigIntArray denom = {0}, stock = {0};
    int ok = 0;
    if (!nombreMoneda || !*nombreMoneda || !deltas || !deltas->items || !stock_actualizado ||
        !acquire_stock_write_lock(&lock))
        return 0;

    if (!cargar_denominaciones_moneda(nombreMoneda, &denom) ||
        !cargar_stock_moneda(nombreMoneda, &stock) || !validar_vectores_moneda(&denom, &stock) ||
        deltas->len != stock.len)
        goto cleanup;

    for (size_t i = 0; i < stock.len; ++i)
    {
        BigInt next = {0};
        int valid = es_texto_bigint_valido(deltas->items[i].digits) &&
                    bigint_add(&stock.items[i], &deltas->items[i], &next) &&
                    bigint_array_set(&stock, i, &next);
        bigint_free(&next);
        if (!valid)
            goto cleanup;
    }

    ok = actualizar_stock_bajo_bloqueo(nombreMoneda, &stock);
    if (ok)
    {
        bigint_array_free(stock_actualizado);
        *stock_actualizado = stock;
        stock = (BigIntArray){0};
    }

cleanup:
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    release_stock_write_lock(&lock);
    return ok;
}

/* funcion validar_consistencia_moneda: contiene la logica principal de esta operacion. */
/* Validate the exact arrays already loaded by the caller. This avoids
 * validating a different stock version from the one used by an exporter.
 */
/* Validate the caller's actual arrays without rereading the ledger.
 * BigInt's public representation must be canonical, including stock zero.
 */
static int validar_bigint_canonico(const BigInt *valor)
{
    return valor && es_texto_bigint_valido(valor->digits) &&
           (valor->digits[0] != '0' || valor->digits[1] == '\0');
}

static int validar_denominaciones(const BigIntArray *denom)
{
    if (!denom || !denom->items || denom->len == 0)
        return 0;
    for (size_t i = 0; i < denom->len; ++i)
    {
        if (!validar_bigint_canonico(&denom->items[i]) || bigint_is_zero(&denom->items[i]))
            return 0;
        if (i != 0 && bigint_compare(&denom->items[i - 1], &denom->items[i]) <= 0)
            return 0;
    }
    return 1;
}

int validar_vectores_moneda(const BigIntArray *denom, const BigIntArray *stock)
{
    if (!validar_denominaciones(denom) || !stock || !stock->items || denom->len != stock->len)
        return 0;
    for (size_t i = 0; i < stock->len; ++i)
        if (!validar_bigint_canonico(&stock->items[i]))
            return 0;
    return 1;
}

int validar_consistencia_moneda(const char *nombreMoneda)
{
    BigIntArray denom = {0};
    BigIntArray stock = {0};
    int ok = 0;

    /* if: comprueba nombreMoneda == NULL || *nombreMoneda == '\0' antes de ejecutar esta rama. */
    if (nombreMoneda == NULL || *nombreMoneda == '\0')
        return 0;

    /* if: comprueba !cargar_denominaciones_moneda(nombreMoneda, &denom) antes de ejecutar esta rama. */
    if (!cargar_denominaciones_moneda(nombreMoneda, &denom))
        goto fin;

    /* if: comprueba !cargar_stock_moneda(nombreMoneda, &stock) antes de ejecutar esta rama. */
    if (!cargar_stock_moneda(nombreMoneda, &stock))
        goto fin;

    ok = validar_vectores_moneda(&denom, &stock);

fin:
    bigint_array_free(&denom);
    bigint_array_free(&stock);
    return ok;
}

/* funcion ruta_o_default: contiene la logica principal de esta operacion. */
static const char *ruta_o_default(const char *ruta, const char *defecto)
{
    /* if: comprueba ruta == NULL || *ruta == '\0' antes de ejecutar esta rama. */
    if (ruta == NULL || *ruta == '\0')
        return defecto;
    return ruta;
}

/* funcion copiar_archivo_binario: contiene la logica principal de esta operacion. */
static int copiar_archivo_binario(const char *origen, const char *destino)
{
    FILE *in = NULL;
    FILE *out = NULL;
    unsigned char buffer[4096];
    size_t leidos;
    int ok = 1;

    /* if: comprueba origen == NULL || destino == NULL antes de ejecutar esta rama. */
    if (origen == NULL || destino == NULL)
        return 0;

    in = fopen(origen, "rb");
    /* if: comprueba in == NULL antes de ejecutar esta rama. */
    if (in == NULL)
        return 0;

    out = fopen(destino, "wb");
    /* if: comprueba out == NULL antes de ejecutar esta rama. */
    if (out == NULL)
    {
        fclose(in);
        return 0;
    }

    /* while: repite el bloque mientras se cumpla (leidos = fread(buffer, 1, sizeof(buffer), in)) > 0. */
    while ((leidos = fread(buffer, 1, sizeof(buffer), in)) > 0)
    {
        /* if: comprueba fwrite(buffer, 1, leidos, out) != leidos antes de ejecutar esta rama. */
        if (fwrite(buffer, 1, leidos, out) != leidos)
        {
            ok = 0;
            break;
        }
    }

    /* if: comprueba ferror(in) antes de ejecutar esta rama. */
    if (ferror(in))
        ok = 0;

    /* if: comprueba fclose(out) != 0 antes de ejecutar esta rama. */
    if (fclose(out) != 0)
        ok = 0;
    fclose(in);

    /* if: comprueba !ok antes de ejecutar esta rama. */
    if (!ok)
        remove(destino);

    return ok;
}

/* Used by atomic snapshot restore; implementation follows below. */
static int cargar_claves_monedas_archivo(const char *archivo, char claves[][MAX_TOKEN],
                                         size_t max_claves, size_t *cantidad);

/* A report/backup destination must never replace the live ledger, the
 * currency table, history or sidecar interprocess lock. Resolve existing
 * aliases by file identity, not merely the path spelling. */
int destino_exportacion_seguro(const char *ruta)
{
    static const char *protected_paths[] = {"stock.txt", "monedas.txt", "historial.txt",
                                            "stock.txt.lock"};
    if (ruta == NULL || ruta[0] == '\0')
        return 0;
    for (size_t i = 0; i < sizeof(protected_paths) / sizeof(protected_paths[0]); ++i)
    {
        const char *known = protected_paths[i];
        if (strcmp(ruta, known) == 0)
            return 0;
#ifdef _WIN32
        HANDLE a = CreateFileA(ruta, FILE_READ_ATTRIBUTES,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                               OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
        HANDLE b = CreateFileA(known, FILE_READ_ATTRIBUTES,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                               OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
        BY_HANDLE_FILE_INFORMATION ia, ib;
        int same = 0;
        if (a != INVALID_HANDLE_VALUE && b != INVALID_HANDLE_VALUE &&
            GetFileInformationByHandle(a, &ia) && GetFileInformationByHandle(b, &ib))
            same = ia.dwVolumeSerialNumber == ib.dwVolumeSerialNumber &&
                   ia.nFileIndexHigh == ib.nFileIndexHigh && ia.nFileIndexLow == ib.nFileIndexLow;
        if (a != INVALID_HANDLE_VALUE)
            CloseHandle(a);
        if (b != INVALID_HANDLE_VALUE)
            CloseHandle(b);
        if (same)
            return 0;
#else
        struct stat a, b;
        if (stat(ruta, &a) == 0 && stat(known, &b) == 0 && a.st_dev == b.st_dev &&
            a.st_ino == b.st_ino)
            return 0;
#endif
    }
    return 1;
}

/* funcion crear_snapshot_stock: contiene la logica principal de esta operacion. */
int crear_snapshot_stock(const char *rutaSnapshot)
{
    const char *ruta = ruta_o_default(rutaSnapshot, "stock_snapshot.txt");
    int ok = 0;
    if (!destino_exportacion_seguro(ruta))
        return 0;

#ifdef _WIN32
    char staging[MAX_PATH] = {0};
    char directory[MAX_PATH] = ".";
    const char *slash = strrchr(ruta, '/');
    const char *backslash = strrchr(ruta, '\\');
    if (backslash && (!slash || backslash > slash))
        slash = backslash;
    if (slash)
    {
        size_t len = (size_t)(slash - ruta);
        if (len == 0 || len >= sizeof(directory))
            return 0;
        memcpy(directory, ruta, len);
        directory[len] = '\0';
    }
    if (!GetTempFileNameA(directory, "snp", 0, staging))
        return 0;
    if (copiar_archivo_binario("stock.txt", staging) &&
        MoveFileExA(staging, ruta, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        ok = 1;
    if (!ok)
        remove(staging);
#else
    size_t len = strlen(ruta);
    if (len > SIZE_MAX - 12)
        return 0;
    char *staging = (char *)malloc(len + 12);
    if (staging == NULL)
        return 0;
    snprintf(staging, len + 12, "%s.tmp.XXXXXX", ruta);
    int fd = mkstemp(staging);
    if (fd >= 0)
    {
        close(fd);
        if (copiar_archivo_binario("stock.txt", staging) && rename(staging, ruta) == 0)
            ok = 1;
        if (!ok)
            remove(staging);
    }
    free(staging);
#endif
    return ok;
}

/* Restore must use the very same interprocess lock and atomic-swap
 * protocol as normal stock mutations. A corrupt or truncated snapshot must
 * never replace the live inventory. */
int restaurar_snapshot_stock(const char *rutaSnapshot)
{
    const char *ruta = ruta_o_default(rutaSnapshot, "stock_snapshot.txt");
    StockWriteLock lock;
    char temporal[1024] = {0};
    char nombres[MAX_LINEAS_STOCK][MAX_TOKEN];
    char nombres_snapshot[MAX_LINEAS_STOCK][MAX_TOKEN];
    size_t cantidad = 0, candidatos = 0;
    int ok = 0;

    if (!ruta || !*ruta || !acquire_stock_write_lock(&lock))
        return 0;

#ifdef _WIN32
    if (GetTempFileNameA(".", "rst", 0, temporal) == 0)
        goto cleanup;
#else
    snprintf(temporal, sizeof(temporal), "stock.txt.tmp.XXXXXX");
    int fd = mkstemp(temporal);
    if (fd < 0)
        goto cleanup;
    close(fd);
#endif

    if (!copiar_archivo_binario(ruta, temporal) ||
        !cargar_claves_monedas_archivo("monedas.txt", nombres, MAX_LINEAS_STOCK, &cantidad) ||
        !cargar_claves_monedas_archivo(temporal, nombres_snapshot, MAX_LINEAS_STOCK, &candidatos) ||
        cantidad == 0 || cantidad != candidatos)
        goto cleanup;

    /* Reject currencies that are missing, renamed or unexpectedly added.
     * Validate each exact denomination count before replacing anything. */
    for (size_t i = 0; i < cantidad; ++i)
    {
        int present = 0;
        BigIntArray denoms = {0}, stock = {0};
        for (size_t j = 0; j < candidatos; ++j)
            if (strcmp(nombres[i], nombres_snapshot[j]) == 0)
                present = 1;
        if (!present || !cargar_denominaciones_moneda(nombres[i], &denoms) ||
            !cargar_datos_moneda(temporal, nombres[i], 1, &stock) || denoms.len != stock.len)
        {
            bigint_array_free(&denoms);
            bigint_array_free(&stock);
            goto cleanup;
        }
        bigint_array_free(&denoms);
        bigint_array_free(&stock);
    }

#ifdef _WIN32
    for (int attempt = 0; attempt < 200; ++attempt)
    {
        if (MoveFileExA(temporal, "stock.txt", MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            ok = 1;
            break;
        }
        DWORD err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_ACCESS_DENIED &&
            err != ERROR_LOCK_VIOLATION)
            break;
        Sleep(10);
    }
#else
    ok = rename(temporal, "stock.txt") == 0;
#endif

cleanup:
    if (!ok && temporal[0])
        remove(temporal);
    release_stock_write_lock(&lock);
    return ok;
}

/* funcion cargar_claves_monedas_archivo: contiene la logica principal de esta operacion. */
static int cargar_claves_monedas_archivo(const char *archivo, char claves[][MAX_TOKEN],
                                         size_t max_claves, size_t *cantidad)
{
    FILE *fp;
    char token[MAX_TOKEN];

    /* if: comprueba archivo == NULL || claves == NULL || cantidad == NULL antes de ejecutar esta rama. */
    if (archivo == NULL || claves == NULL || cantidad == NULL)
        return 0;

    *cantidad = 0;
    fp = fopen(archivo, "r");
    /* if: comprueba fp == NULL antes de ejecutar esta rama. */
    if (fp == NULL)
        return 0;

    /* while: repite el bloque mientras se cumpla fscanf(fp, "%255s", token) == 1. */
    while (fscanf(fp, "%255s", token) == 1)
    {
        size_t i;
        int repetida = 0;

        /* if: comprueba strcmp(token, "-1") == 0 || es_texto_bigint_valido(token) antes de ejecutar esta rama. */
        if (strcmp(token, "-1") == 0 || es_texto_bigint_valido(token))
            continue;

        /* for: itera segun i = 0; i < *cantidad; i++ para recorrer el bloque. */
        for (i = 0; i < *cantidad; i++)
        {
            /* if: comprueba strcmp(claves[i], token) == 0 antes de ejecutar esta rama. */
            if (strcmp(claves[i], token) == 0)
            {
                repetida = 1;
                break;
            }
        }

        /* Duplicate currency sections make a stock snapshot ambiguous.
         * Never silently coalesce them when validating a restoration. */
        if (repetida)
        {
            fclose(fp);
            return 0;
        }

        /* if: comprueba *cantidad >= max_claves antes de ejecutar esta rama. */
        if (*cantidad >= max_claves)
        {
            fclose(fp);
            return 0;
        }

        snprintf(claves[*cantidad], MAX_TOKEN, "%s", token);
        (*cantidad)++;
    }

    fclose(fp);
    return 1;
}

/* funcion exportar_reporte_global: contiene la logica principal de esta operacion. */
int exportar_reporte_global(const char *rutaReporte)
{
    const char *ruta = ruta_o_default(rutaReporte, "reporte_global.txt");
    if (!destino_exportacion_seguro(ruta))
        return 0;
    FILE *fp = NULL;
    char monedas[128][MAX_TOKEN];
    size_t cantidad_monedas = 0;
    size_t i;
    BigInt total_piezas_global = {0};
    BigInt total_valor_global = {0};
    int ok = 0;

    /* if: comprueba !cargar_claves_monedas_archivo("monedas.txt", monedas, 128, &cantidad... antes de ejecutar esta rama. */
    if (!cargar_claves_monedas_archivo("monedas.txt", monedas, 128, &cantidad_monedas))
        return 0;

    fp = fopen(ruta, "w");
    /* if: comprueba fp == NULL antes de ejecutar esta rama. */
    if (fp == NULL)
        return 0;

    /* if: comprueba !bigint_init(&total_piezas_global, "0") || !bigint_init(&total_valor_... antes de ejecutar esta rama. */
    if (!bigint_init(&total_piezas_global, "0") || !bigint_init(&total_valor_global, "0"))
        goto cleanup;

    {
        time_t ahora = time(NULL);
        struct tm *tm_info = localtime(&ahora);
        /* if: comprueba tm_info != NULL antes de ejecutar esta rama. */
        if (tm_info != NULL)
        {
            fprintf(fp,
                    "Reporte global de inventario\n"
                    "Generado: %04d-%02d-%02d %02d:%02d:%02d\n\n",
                    tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday,
                    tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);
        }
        else
        {
            fprintf(fp, "Reporte global de inventario\n\n");
        }
    }

    /* for: itera segun i = 0; i < cantidad_monedas; i++ para recorrer el bloque. */
    for (i = 0; i < cantidad_monedas; i++)
    {
        BigIntArray denom = {0};
        BigIntArray stock = {0};
        BigInt total_piezas = {0};
        BigInt total_valor = {0};
        size_t j;

        /* if: comprueba !cargar_denominaciones_moneda(monedas[i], &denom) || antes de ejecutar esta rama. */
        if (!cargar_denominaciones_moneda(monedas[i], &denom) ||
            !cargar_stock_moneda(monedas[i], &stock) || denom.len == 0 || stock.len != denom.len)
        {
            bigint_array_free(&denom);
            bigint_array_free(&stock);
            continue;
        }

        /* if: comprueba !bigint_init(&total_piezas, "0") || !bigint_init(&total_valor, "0") antes de ejecutar esta rama. */
        if (!bigint_init(&total_piezas, "0") || !bigint_init(&total_valor, "0"))
        {
            bigint_array_free(&denom);
            bigint_array_free(&stock);
            bigint_free(&total_piezas);
            bigint_free(&total_valor);
            goto cleanup;
        }

        /* for: itera segun j = 0; j < denom.len; j++ para recorrer el bloque. */
        for (j = 0; j < denom.len; j++)
        {
            BigInt nuevo_total_piezas = {0};
            BigInt parcial_valor = {0};
            BigInt nuevo_total_valor = {0};

            /* if: comprueba !bigint_add(&total_piezas, &stock.items[j], &nuevo_total_piezas) || antes de ejecutar esta rama. */
            if (!bigint_add(&total_piezas, &stock.items[j], &nuevo_total_piezas) ||
                !bigint_multiply(&denom.items[j], &stock.items[j], &parcial_valor) ||
                !bigint_add(&total_valor, &parcial_valor, &nuevo_total_valor))
            {
                bigint_free(&nuevo_total_piezas);
                bigint_free(&parcial_valor);
                bigint_free(&nuevo_total_valor);
                bigint_array_free(&denom);
                bigint_array_free(&stock);
                bigint_free(&total_piezas);
                bigint_free(&total_valor);
                goto cleanup;
            }

            bigint_free(&total_piezas);
            total_piezas = nuevo_total_piezas;
            bigint_free(&total_valor);
            total_valor = nuevo_total_valor;
            bigint_free(&parcial_valor);
        }

        fprintf(fp,
                "Moneda: %s\n"
                "  Denominaciones: %zu\n"
                "  Piezas en stock: %s\n"
                "  Valor total: %s c\n\n",
                monedas[i], denom.len, total_piezas.digits, total_valor.digits);

        {
            BigInt nuevo_global_piezas = {0};
            BigInt nuevo_global_valor = {0};

            /* if: comprueba !bigint_add(&total_piezas_global, &total_piezas, &nuevo_global_piezas... antes de ejecutar esta rama. */
            if (!bigint_add(&total_piezas_global, &total_piezas, &nuevo_global_piezas) ||
                !bigint_add(&total_valor_global, &total_valor, &nuevo_global_valor))
            {
                bigint_free(&nuevo_global_piezas);
                bigint_free(&nuevo_global_valor);
                bigint_array_free(&denom);
                bigint_array_free(&stock);
                bigint_free(&total_piezas);
                bigint_free(&total_valor);
                goto cleanup;
            }

            bigint_free(&total_piezas_global);
            total_piezas_global = nuevo_global_piezas;
            bigint_free(&total_valor_global);
            total_valor_global = nuevo_global_valor;
        }

        bigint_array_free(&denom);
        bigint_array_free(&stock);
        bigint_free(&total_piezas);
        bigint_free(&total_valor);
    }

    fprintf(fp,
            "Totales globales\n"
            "  Monedas procesadas: %zu\n"
            "  Piezas globales: %s\n"
            "  Valor global: %s c\n",
            cantidad_monedas, total_piezas_global.digits, total_valor_global.digits);

    ok = 1;

cleanup:
    bigint_free(&total_piezas_global);
    bigint_free(&total_valor_global);
    /* if: comprueba fp != NULL antes de ejecutar esta rama. */
    if (fp != NULL)
    {
        fclose(fp);
        /* if: comprueba !ok antes de ejecutar esta rama. */
        if (!ok)
            remove(ruta);
    }
    return ok;
}
