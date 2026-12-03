#include "logger.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *g_log = NULL;
static int g_log_failed = 0;

/* funcion logger_init: contiene la logica principal de esta operacion. */
int logger_init(const char *path)
{
    /* if: comprueba path == NULL antes de ejecutar esta rama. */
    if (path == NULL)
        return 0;
    if (g_log != NULL)
    {
        fclose(g_log);
        g_log = NULL;
    }
    g_log_failed = 0;
    g_log = fopen(path, "a");
    return g_log != NULL;
}

/* funcion logger_close: contiene la logica principal de esta operacion. */
int logger_close_checked(void)
{
    int ok = !g_log_failed;
    if (g_log)
    {
        if (fclose(g_log) != 0)
            ok = 0;
        g_log = NULL;
    }
    g_log_failed = 0;
    return ok;
}

void logger_close(void)
{
    (void)logger_close_checked();
}

/* funcion logger_vlog: contiene la logica principal de esta operacion. */
/* Format once into an owned buffer before writing. Keep the explicit byte
 * count: a formatted NUL is untrusted data too, not the end of the record.
 * The public void interface remains compatible with existing CLI callers.
 */
static void logger_vlog(const char *prefix, const char *fmt, va_list ap)
{
    if (!g_log || !fmt)
        return;

    va_list measure;
    va_copy(measure, ap);
    int length = vsnprintf(NULL, 0, fmt, measure);
    va_end(measure);
    if (length < 0)
    {
        g_log_failed = 1;
        fputs("ERROR: diagnostic formatting failed\n", stderr);
        return;
    }

    char *message = malloc((size_t)length + 1);
    if (!message)
    {
        g_log_failed = 1;
        fputs("ERROR: diagnostic allocation failed\n", stderr);
        return;
    }

    int written = vsnprintf(message, (size_t)length + 1, fmt, ap);
    if (written != length)
    {
        free(message);
        g_log_failed = 1;
        fputs("ERROR: diagnostic formatting failed\n", stderr);
        return;
    }

    int ok = fprintf(g_log, "%s: ", prefix) >= 0;
    for (int i = 0; ok && i < length; ++i)
    {
        unsigned char c = (unsigned char)message[i];
        if (c == '\n')
            ok = fputs("\\n", g_log) != EOF;
        else if (c == '\r')
            ok = fputs("\\r", g_log) != EOF;
        else if (c < 32 || c == 127)
            ok = fputc('?', g_log) != EOF;
        else
            ok = fputc(c, g_log) != EOF;
    }
    free(message);
    if (ok)
        ok = fputc('\n', g_log) != EOF;
    if (fflush(g_log) == EOF || !ok)
    {
        g_log_failed = 1;
        fputs("ERROR: diagnostic write failed\n", stderr);
    }
}

/* funcion logger_info: contiene la logica principal de esta operacion. */
void logger_info(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    logger_vlog("INFO", fmt, ap);
    va_end(ap);
}

/* funcion logger_error: contiene la logica principal de esta operacion. */
void logger_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    logger_vlog("ERROR", fmt, ap);
    va_end(ap);
}
