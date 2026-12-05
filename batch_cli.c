#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "batch_cli.h"
#include "bigint.h"
#include "moneda_gestion.h"
#include "algoritmo_cambio.h"
#include "csv_io.h"
#include "logger.h"
#include "progvoraz_locale.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#endif

/* funcion trim: contiene la logica principal de esta operacion. */
static char *trim(char *s)
{
    /* if: comprueba s == NULL antes de ejecutar esta rama. */
    if (s == NULL)
        return s;
    /* while: repite el bloque mientras se cumpla *s && (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n'). */
    while (*s && (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n'))
        s++;
    size_t len = strlen(s);
    if (len == 0)
        return s;
    char *end = s + len - 1;
    /* while: repite el bloque mientras se cumpla end >= s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'). */
    while (end >= s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
        *end-- = '\0';
    return s;
}

/* Reject signed counts, overflow and trailing junk. The SIZE_MAX value
 * is reserved by the solver as "unlimited" and is never a valid CSV bound. */
static int range_decimal(const char *begin, const char *end, size_t *out)
{
    size_t value = 0;
    if (!begin || !end || !out || begin >= end)
        return 0;
    for (const char *p = begin; p < end; ++p)
    {
        if (*p < '0' || *p > '9')
            return 0;
        size_t digit = (size_t)(*p - '0');
        if (value > (((size_t)-1) - digit) / 10)
            return 0;
        value = value * 10 + digit;
    }
    if (value == (size_t)-1)
        return 0;
    *out = value;
    return 1;
}

static int parse_coin_range(const char *text, size_t *minimum, size_t *maximum)
{
    if (!minimum || !maximum)
        return 0;
    *minimum = 0;
    *maximum = (size_t)-1;
    if (!text || !*text)
        return 1;
    const char *end = text + strlen(text);
    if (text[0] == '=')
    {
        if (!range_decimal(text + 1, end, minimum))
            return 0;
        *maximum = *minimum;
        return 1;
    }
    const char *dash = strchr(text, '-');
    if (!dash)
        return range_decimal(text, end, maximum);
    return range_decimal(text, dash, minimum) && range_decimal(dash + 1, end, maximum) &&
           *minimum <= *maximum;
}

/* CSV inputs must never silently turn a typo into a stock operation. */
static int valid_batch_mode(const char *text)
{
    if (text == NULL || *text == '\0')
        return 1;
    if (text[1] != '\0')
        return 0;
    int mode = tolower((unsigned char)text[0]);
    return mode == 'a' || mode == 'b' || mode == 'c';
}

static const char *batch_note_invalid_range(void)
{
    return progvoraz_tr("rango invalido", "invalid range");
}

static int write_csv_header(FILE *out)
{
    const char *hdr_es[] = {"modo", "moneda", "monto", "resultado", "nota"};
    const char *hdr_en[] = {"mode", "currency", "amount", "result", "note"};
    return csv_write_row(out, progvoraz_lang_is_english() ? hdr_en : hdr_es, 5);
}

static const char *batch_note_invalid_amount(void)
{
    return progvoraz_tr("monto invalido", "invalid amount");
}

static const char *batch_note_currency_not_found(void)
{
    return progvoraz_tr("moneda no encontrada", "currency not found");
}

static const char *batch_note_stock_not_found(void)
{
    return progvoraz_tr("stock no encontrado", "stock not found");
}

static const char *batch_note_no_solution(void)
{
    return progvoraz_tr("sin solucion", "no solution");
}

/* Distinguish a normal EOF from an allocation/read error. Embedded NUL
 * and control characters must not silently truncate or merge input tokens. */
static char *batch_read_line(FILE *fp, int *ok, int *invalid)
{
    size_t capacity = 4096, length = 0;
    int ch;
    char *buffer = malloc(capacity);
    *invalid = 0;
    if (!buffer)
    {
        *ok = 0;
        return NULL;
    }

    while ((ch = fgetc(fp)) != EOF && ch != '\n')
    {
        if (length + 1 >= capacity)
        {
            if (capacity > SIZE_MAX / 2)
            {
                *ok = 0;
                free(buffer);
                return NULL;
            }
            size_t next = capacity * 2;
            char *replacement = realloc(buffer, next);
            if (!replacement)
            {
                *ok = 0;
                free(buffer);
                return NULL;
            }
            buffer = replacement;
            capacity = next;
        }
        if (ch == 0)
            *invalid = 1;
        buffer[length++] = (char)ch;
    }
    if (ferror(fp))
    {
        *ok = 0;
        free(buffer);
        return NULL;
    }
    if (ch == EOF && length == 0)
    {
        free(buffer);
        return NULL;
    }
    if (length && buffer[length - 1] == '\r')
        --length;
    for (size_t i = 0; i < length; ++i)
        if ((unsigned char)buffer[i] < 32 && buffer[i] != '\t')
            *invalid = 1;
    buffer[length] = '\0';
    return buffer;
}

/* The input format is the original unquoted, at-most-four-column grammar.
 * Reject extra fields instead of silently ignoring them. */
static int batch_split(char *line, char **cols)
{
    char *p = line;
    for (size_t i = 0; i < 4; ++i)
    {
        char *comma = strchr(p, ',');
        if (comma)
        {
            if (i == 3)
                return 0;
            *comma = '\0';
        }
        cols[i] = trim(p);
        if (!comma)
            break;
        p = comma + 1;
    }
    return 1;
}

/* Keep the legacy first-eight-denomination detail contract, but never
 * truncate any integer. All arithmetic and allocation failures propagate. */
static int batch_write_solution(FILE *out, const char *currency, const char *amount,
                                const BigIntArray *denom, const BigIntArray *sol)
{
    BigInt total = {0};
    char *summary = NULL, *note = NULL;
    int ok = 0;
    size_t detail_len = 0, count = sol->len < 8 ? sol->len : 8;
    if (sol->len != denom->len || !bigint_init(&total, "0"))
        goto cleanup;

    for (size_t i = 0; i < sol->len; ++i)
    {
        if (!bigint_add(&total, &sol->items[i], &total))
            goto cleanup;
        if (i < count)
        {
            size_t a = strlen(denom->items[i].digits), b = strlen(sol->items[i].digits);
            if (a > SIZE_MAX - b || a + b > SIZE_MAX - 2 || a + b + 2 == SIZE_MAX ||
                detail_len > SIZE_MAX - 1 - (a + b + 2))
                goto cleanup;
            detail_len += a + b + 2;
        }
    }
    size_t total_len = strlen(total.digits);
    if (total_len > SIZE_MAX - sizeof("OK total="))
        goto cleanup;
    summary = malloc(total_len + sizeof("OK total="));
    note = malloc(detail_len + 1);
    if (!summary || !note)
        goto cleanup;

    memcpy(summary, "OK total=", sizeof("OK total=") - 1);
    memcpy(summary + sizeof("OK total=") - 1, total.digits, total_len + 1);
    char *cursor = note;
    for (size_t i = 0; i < count; ++i)
    {
        size_t a = strlen(denom->items[i].digits), b = strlen(sol->items[i].digits);
        memcpy(cursor, denom->items[i].digits, a);
        cursor += a;
        *cursor++ = ':';
        memcpy(cursor, sol->items[i].digits, b);
        cursor += b;
        *cursor++ = ';';
    }
    *cursor = '\0';
    const char *row[] = {"", currency, amount, summary, note};
    ok = csv_write_row(out, row, 5);

cleanup:
    free(summary);
    free(note);
    bigint_free(&total);
    return ok;
}

/* Prevent a write-mode output stream from truncating its CSV input.
 * Identity is checked before opening output, including hard links/symlinks.
 * On Windows file IDs are checked rather than relying on path spelling. */
static int batch_is_same_existing_file(const char *input, const char *output)
{
    if (input == NULL || output == NULL)
        return 0;
    while (input[0] == '.' && (input[1] == '/' || input[1] == '\\'))
        input += 2;
    while (output[0] == '.' && (output[1] == '/' || output[1] == '\\'))
        output += 2;
#ifdef _WIN32
    if (_stricmp(input, output) == 0)
        return 1;
#else
    if (strcmp(input, output) == 0)
        return 1;
#endif
#ifdef _WIN32
    HANDLE first = CreateFileA(input, FILE_READ_ATTRIBUTES,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                               OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    HANDLE second = CreateFileA(output, FILE_READ_ATTRIBUTES,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    int same = 0;
    BY_HANDLE_FILE_INFORMATION a, b;
    if (first != INVALID_HANDLE_VALUE && second != INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(first, &a) && GetFileInformationByHandle(second, &b))
        same = a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
               a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
    if (first != INVALID_HANDLE_VALUE)
        CloseHandle(first);
    if (second != INVALID_HANDLE_VALUE)
        CloseHandle(second);
    return same;
#else
    struct stat a, b;
    if (stat(input, &a) != 0 || stat(output, &b) != 0)
        return 0;
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
#endif
}

/* Batch reports and diagnostics may not modify the persistent tables
 * even when the input CSV is an unrelated file. */
static int batch_safe_output_target(const char *path)
{
    if (path == NULL)
        return 1;
    static const char *protected_data[] = {"stock.txt", "monedas.txt", "historial.txt",
                                           "stock.txt.lock"};
    for (size_t i = 0; i < sizeof(protected_data) / sizeof(protected_data[0]); ++i)
        if (batch_is_same_existing_file(path, protected_data[i]))
            return 0;
    return 1;
}

/* Staging must reside beside the final destination so publication cannot
 * cross filesystem boundaries. Refuse devices, directories and symlinks.
 */
static int batch_regular_destination(const char *path)
{
    if (!path || !*path)
        return 0;
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
    }
    return !(attrs &
             (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DEVICE));
#else
    struct stat status;
    if (lstat(path, &status) == 0)
        return S_ISREG(status.st_mode);
    return errno == ENOENT;
#endif
}

/* The caller owns the returned path and must remove it on every failure. */
static FILE *batch_open_stage(const char *destination, char **staging)
{
    *staging = NULL;
    if (!batch_regular_destination(destination))
        return NULL;
#ifdef _WIN32
    char absolute[MAX_PATH], temporary[MAX_PATH];
    char *filename = NULL;
    DWORD length = GetFullPathNameA(destination, MAX_PATH, absolute, &filename);
    if (!length || length >= MAX_PATH || !filename)
        return NULL;
    *filename = '\0';
    if (!GetTempFileNameA(absolute, "csv", 0, temporary))
        return NULL;
    char *path = malloc(strlen(temporary) + 1);
    if (!path)
    {
        remove(temporary);
        return NULL;
    }
    strcpy(path, temporary);
    FILE *stream = fopen(path, "w");
#else
    size_t len = strlen(destination);
    if (len > SIZE_MAX - sizeof(".tmp.XXXXXX"))
        return NULL;
    char *path = malloc(len + sizeof(".tmp.XXXXXX"));
    if (!path)
        return NULL;
    snprintf(path, len + sizeof(".tmp.XXXXXX"), "%s.tmp.XXXXXX", destination);
    int fd = mkstemp(path);
    if (fd < 0)
    {
        free(path);
        return NULL;
    }
    FILE *stream = fdopen(fd, "w");
    if (!stream)
        close(fd);
#endif
    if (!stream)
    {
        remove(path);
        free(path);
        return NULL;
    }
    *staging = path;
    return stream;
}

static int batch_publish_stage(const char *staging, const char *destination)
{
    if (!batch_safe_output_target(destination) || !batch_regular_destination(destination))
        return 0;
#ifdef _WIN32
    return MoveFileExA(staging, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) !=
           0;
#else
    return rename(staging, destination) == 0;
#endif
}

/* funcion batch_process_file: contiene la logica principal de esta operacion. */
int batch_process_file(const char *rutaEntrada, const char *rutaSalida, const char *rutaLog)
{
    FILE *in = NULL;
    FILE *out = NULL;
    char *staging = NULL;
    int ok = 1;
    /* if: comprueba rutaEntrada == NULL antes de ejecutar esta rama. */
    if (rutaEntrada == NULL)
        return 0;
    if (!batch_safe_output_target(rutaSalida) || !batch_safe_output_target(rutaLog) ||
        batch_is_same_existing_file(rutaEntrada, rutaSalida) ||
        batch_is_same_existing_file(rutaEntrada, rutaLog) ||
        batch_is_same_existing_file(rutaSalida, rutaLog))
    {
        fprintf(stderr, "Entrada, salida y registro deben usar archivos diferentes.\n");
        return 0;
    }

    /* if: comprueba rutaLog antes de ejecutar esta rama. */
    if (rutaLog && !logger_init(rutaLog))
    {
        fprintf(stderr, "No se pudo abrir el archivo de registro.\n");
        return 0;
    }

    in = fopen(rutaEntrada, "rb");
    /* if: comprueba !in antes de ejecutar esta rama. */
    if (!in)
    {
        logger_error("No se pudo abrir entrada %s", rutaEntrada);
        /* if: comprueba rutaLog antes de ejecutar esta rama. */
        if (rutaLog)
            logger_close();
        return 0;
    }

    out = rutaSalida ? batch_open_stage(rutaSalida, &staging) : stdout;
    /* if: comprueba !out antes de ejecutar esta rama. */
    if (!out)
    {
        logger_error("No se pudo abrir salida %s", rutaSalida);
        fclose(in);
        /* if: comprueba rutaLog antes de ejecutar esta rama. */
        if (rutaLog)
            logger_close();
        return 0;
    }

    /* Reuse core processing implemented below via helper. */
    {
        /* Cabecera CSV de salida */
        ok = write_csv_header(out);

        size_t lineno = 0;
        char *linea = NULL;
        int invalid = 0;
        while (ok && (linea = batch_read_line(in, &ok, &invalid)) != NULL)
        {
            lineno++;
            char *cols[4] = {NULL, NULL, NULL, NULL};
            if (invalid || !batch_split(linea, cols))
            {
                const char *row[] = {"", "", "", "ERROR",
                                     progvoraz_tr("fila invalida", "invalid row")};
                ok = csv_write_row(out, row, 5);
                logger_error("Line %zu: invalid CSV row", lineno);
                free(linea);
                continue;
            }
            if (!*cols[0] && !cols[1])
            {
                free(linea);
                continue;
            }

            char modo = cols[0] && cols[0][0] ? (char)tolower((unsigned char)cols[0][0]) : 'a';
            char *moneda = cols[1] ? cols[1] : "";
            char *monto_txt = cols[2] ? cols[2] : "0";
            size_t min_m = 0, max_m = (size_t)-1;

            /* Saltar cabecera si aparece. */
            /* if: comprueba lineno == 1 antes de ejecutar esta rama. */
            if (lineno == 1)
            {
                char tmp0[16];
                strncpy(tmp0, cols[0] ? cols[0] : "", sizeof(tmp0) - 1);
                tmp0[sizeof(tmp0) - 1] = '\0';
                /* for: itera segun char *t = tmp0; *t; ++t para recorrer el bloque. */
                for (char *t = tmp0; *t; ++t)
                    *t = (char)tolower((unsigned char)*t);
                /* if: comprueba strcmp(tmp0, "mode") == 0 || strcmp(tmp0, "modo") == 0 || strcmp(tmp0... antes de ejecutar esta rama. */
                if (strcmp(tmp0, "mode") == 0 || strcmp(tmp0, "modo") == 0)
                {
                    free(linea);
                    linea = NULL;
                    continue;
                }
            }

            /* Normal flow: cargar denominaciones (y stock si modo b/c). */
            if (!valid_batch_mode(cols[0]))
            {
                const char *row[] = {"", "", monto_txt, "ERROR",
                                     progvoraz_tr("modo invalido", "invalid mode")};
                ok = csv_write_row(out, row, 5);
                free(linea);
                continue;
            }
            if (!parse_coin_range(cols[3], &min_m, &max_m))
            {
                const char *row[] = {"", "", monto_txt, "ERROR", batch_note_invalid_range()};
                ok = csv_write_row(out, row, 5);
                logger_error("Line %zu: invalid coin range", lineno);
                free(linea);
                continue;
            }

            moneda = (char *)progvoraz_map_currency_key(moneda);
            BigIntArray denom = {0};
            BigIntArray stock = {0};
            BigInt monto = {0};
            BigIntArray sol = {0};

            /* if: comprueba !bigint_init(&monto, monto_txt) antes de ejecutar esta rama. */
            if (!bigint_init(&monto, monto_txt))
            {
                const char *row[] = {"", "", monto_txt, "ERROR", batch_note_invalid_amount()};
                ok = csv_write_row(out, row, 5);
                logger_error("Line %zu: invalid amount: %s", lineno, monto_txt);
                bigint_free(&monto);
                free(linea);
                continue;
            }

            /* if: comprueba !cargar_denominaciones_moneda(moneda, &denom) antes de ejecutar esta rama. */
            if (!cargar_denominaciones_moneda(moneda, &denom))
            {
                const char *row[] = {"", "", monto_txt, "ERROR", batch_note_currency_not_found()};
                ok = csv_write_row(out, row, 5);
                logger_error("Line %zu: currency not found: %s", lineno, moneda);
                bigint_free(&monto);
                free(linea);
                continue;
            }

            int found = 0;
            /* if: comprueba modo == 'b' || modo == 'c' antes de ejecutar esta rama. */
            if (modo == 'b' || modo == 'c')
            {
                /* if: comprueba !cargar_stock_moneda(moneda, &stock) antes de ejecutar esta rama. */
                if (!cargar_stock_moneda(moneda, &stock))
                {
                    const char *row[] = {"", "", monto_txt, "ERROR", batch_note_stock_not_found()};
                    ok = csv_write_row(out, row, 5);
                    logger_error("Line %zu: stock not found: %s", lineno, moneda);
                    bigint_free(&monto);
                    bigint_array_free(&denom);
                    free(linea);
                    continue;
                }
            }

            /* if: comprueba modo == 'a' antes de ejecutar esta rama. */
            if (modo == 'a')
            {
                /* if: comprueba max_m == (size_t)-1 antes de ejecutar esta rama. */
                if (max_m == (size_t)-1)
                    found = calcular_cambio_optimo(&monto, &denom, &sol);
                else
                    found = calcular_cambio_optimo_con_rango(&monto, &denom, min_m, max_m, &sol);
            }
            else
            {
                /* if: comprueba max_m == (size_t)-1 antes de ejecutar esta rama. */
                if (max_m == (size_t)-1)
                    found = calcular_cambio_optimo_stock(&monto, &denom, &stock, &sol);
                else
                    found = calcular_cambio_optimo_stock_con_rango(&monto, &denom, &stock, min_m,
                                                                   max_m, &sol);
            }

            /* if: comprueba found antes de ejecutar esta rama. */
            if (found)
            {
                ok = batch_write_solution(out, moneda, monto_txt, &denom, &sol);
                logger_info("Linea %zu: OK %s %s", lineno, moneda, monto_txt);
            }
            else
            {
                const char *row[] = {"", moneda, monto_txt, "NO", batch_note_no_solution()};
                ok = csv_write_row(out, row, 5);
                logger_info("Linea %zu: no solution %s %s", lineno, moneda, monto_txt);
            }

            bigint_free(&monto);
            bigint_array_free(&denom);
            bigint_array_free(&stock);
            bigint_array_free(&sol);
            free(linea);
        }
    }

    /* if: comprueba in antes de ejecutar esta rama. */
    if (in && fclose(in) != 0)
        ok = 0;
    /* if: comprueba out && out != stdout antes de ejecutar esta rama. */
    if (out && fflush(out) != 0)
        ok = 0;
    if (out && out != stdout && fclose(out) != 0)
        ok = 0;
    /* if: comprueba rutaLog antes de ejecutar esta rama. */
    if (rutaLog && !logger_close_checked())
        ok = 0;

    /* Only a fully successful computation may replace the old CSV. */
    if (staging)
    {
        if (ok && (batch_is_same_existing_file(rutaEntrada, rutaSalida) ||
                   batch_is_same_existing_file(rutaLog, rutaSalida) ||
                   !batch_publish_stage(staging, rutaSalida)))
            ok = 0;
        if (!ok)
            remove(staging);
        free(staging);
    }
    return ok;
}

/* funcion batch_process_stream: contiene la logica principal de esta operacion. */
int batch_process_stream(const char *rutaLog)
{
    /* if: comprueba rutaLog antes de ejecutar esta rama. */
    if (!batch_safe_output_target(rutaLog))
    {
        fprintf(stderr, "Ruta de registro reservada para datos operativos.\n");
        return 0;
    }
    if (rutaLog && !logger_init(rutaLog))
    {
        fprintf(stderr, "No se pudo abrir el archivo de registro.\n");
        return 0;
    }

    /* Windows text streams can interpret Ctrl-Z as EOF. The CSV parser,
     * not the C runtime, must decide which bytes invalidate a record. */
#ifdef _WIN32
    int previous_mode = _setmode(_fileno(stdin), _O_BINARY);
    if (previous_mode == -1)
    {
        if (rutaLog)
            logger_close();
        return 0;
    }
#endif
    /* Cabecera CSV de salida */
    int ok = write_csv_header(stdout);

    size_t lineno = 0;
    char *linea = NULL;
    int invalid = 0;
    while (ok && (linea = batch_read_line(stdin, &ok, &invalid)) != NULL)
    {
        lineno++;
        char *cols[4] = {NULL, NULL, NULL, NULL};
        if (invalid || !batch_split(linea, cols))
        {
            const char *row[] = {"", "", "", "ERROR", progvoraz_tr("fila invalida", "invalid row")};
            ok = csv_write_row(stdout, row, 5);
            logger_error("Line %zu: invalid CSV row", lineno);
            free(linea);
            continue;
        }
        if (!*cols[0] && !cols[1])
        {
            free(linea);
            continue;
        }

        char modo = cols[0] && cols[0][0] ? (char)tolower((unsigned char)cols[0][0]) : 'a';
        char *moneda = cols[1] ? cols[1] : "";
        char *monto_txt = cols[2] ? cols[2] : "0";
        size_t min_m = 0, max_m = (size_t)-1;

        /* if: comprueba lineno == 1 antes de ejecutar esta rama. */
        if (lineno == 1)
        {
            char tmp0[16];
            strncpy(tmp0, cols[0] ? cols[0] : "", sizeof(tmp0) - 1);
            tmp0[sizeof(tmp0) - 1] = '\0';
            /* for: itera segun char *t = tmp0; *t; ++t para recorrer el bloque. */
            for (char *t = tmp0; *t; ++t)
                *t = (char)tolower((unsigned char)*t);
            /* if: comprueba strcmp(tmp0, "mode") == 0 || strcmp(tmp0, "modo") == 0 antes de ejecutar esta rama. */
            if (strcmp(tmp0, "mode") == 0 || strcmp(tmp0, "modo") == 0)
            {
                free(linea);
                linea = NULL;
                continue;
            }
        }

        if (!valid_batch_mode(cols[0]))
        {
            const char *row[] = {"", "", monto_txt, "ERROR",
                                 progvoraz_tr("modo invalido", "invalid mode")};
            ok = csv_write_row(stdout, row, 5);
            free(linea);
            continue;
        }
        if (!parse_coin_range(cols[3], &min_m, &max_m))
        {
            const char *row[] = {"", "", monto_txt, "ERROR", batch_note_invalid_range()};
            ok = csv_write_row(stdout, row, 5);
            logger_error("Line %zu: invalid coin range", lineno);
            free(linea);
            continue;
        }

        moneda = (char *)progvoraz_map_currency_key(moneda);

        BigIntArray denom = {0};
        BigIntArray stock = {0};
        BigInt monto = {0};
        BigIntArray sol = {0};

        /* if: comprueba !bigint_init(&monto, monto_txt) antes de ejecutar esta rama. */
        if (!bigint_init(&monto, monto_txt))
        {
            const char *row[] = {"", "", monto_txt, "ERROR", batch_note_invalid_amount()};
            ok = csv_write_row(stdout, row, 5);
            logger_error("Line %zu: invalid amount: %s", lineno, monto_txt);
            bigint_free(&monto);
            free(linea);
            continue;
        }

        /* if: comprueba !cargar_denominaciones_moneda(moneda, &denom) antes de ejecutar esta rama. */
        if (!cargar_denominaciones_moneda(moneda, &denom))
        {
            const char *row[] = {"", "", monto_txt, "ERROR", batch_note_currency_not_found()};
            ok = csv_write_row(stdout, row, 5);
            logger_error("Line %zu: currency not found: %s", lineno, moneda);
            bigint_free(&monto);
            free(linea);
            continue;
        }

        int found = 0;
        /* if: comprueba modo == 'b' || modo == 'c' antes de ejecutar esta rama. */
        if (modo == 'b' || modo == 'c')
        {
            /* if: comprueba !cargar_stock_moneda(moneda, &stock) antes de ejecutar esta rama. */
            if (!cargar_stock_moneda(moneda, &stock))
            {
                const char *row[] = {"", "", monto_txt, "ERROR", batch_note_stock_not_found()};
                ok = csv_write_row(stdout, row, 5);
                logger_error("Line %zu: stock not found: %s", lineno, moneda);
                bigint_free(&monto);
                bigint_array_free(&denom);
                free(linea);
                continue;
            }
        }

        /* if: comprueba modo == 'a' antes de ejecutar esta rama. */
        if (modo == 'a')
        {
            /* if: comprueba max_m == (size_t)-1 antes de ejecutar esta rama. */
            if (max_m == (size_t)-1)
                found = calcular_cambio_optimo(&monto, &denom, &sol);
            else
                found = calcular_cambio_optimo_con_rango(&monto, &denom, min_m, max_m, &sol);
        }
        else
        {
            /* if: comprueba max_m == (size_t)-1 antes de ejecutar esta rama. */
            if (max_m == (size_t)-1)
                found = calcular_cambio_optimo_stock(&monto, &denom, &stock, &sol);
            else
                found = calcular_cambio_optimo_stock_con_rango(&monto, &denom, &stock, min_m, max_m,
                                                               &sol);
        }

        /* if: comprueba found antes de ejecutar esta rama. */
        if (found)
        {
            ok = batch_write_solution(stdout, moneda, monto_txt, &denom, &sol);
            logger_info("Linea %zu: OK %s %s", lineno, moneda, monto_txt);
        }
        else
        {
            const char *row[] = {"", moneda, monto_txt, "NO", batch_note_no_solution()};
            ok = csv_write_row(stdout, row, 5);
            logger_info("Linea %zu: no solution %s %s", lineno, moneda, monto_txt);
        }

        bigint_free(&monto);
        bigint_array_free(&denom);
        bigint_array_free(&stock);
        bigint_array_free(&sol);
        free(linea);
    }

    /* if: comprueba rutaLog antes de ejecutar esta rama. */
    if (rutaLog && !logger_close_checked())
        ok = 0;
    if (fflush(stdout) != 0)
        ok = 0;
#ifdef _WIN32
    if (_setmode(_fileno(stdin), previous_mode) == -1)
        ok = 0;
#endif
    return ok;
}
