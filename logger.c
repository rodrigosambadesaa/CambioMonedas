#include "logger.h"
#include "logger_escape.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *g_log = NULL;
static int g_log_failed = 0;

int logger_init(const char *path)
{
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

static int logger_file_sink(void *context, const char *bytes, size_t length)
{
    return fwrite(bytes, 1, length, (FILE *)context) == length;
}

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
    if (ok)
        ok = logger_escape_record(message, (size_t)length, logger_file_sink, g_log);
    free(message);
    if (ok)
        ok = fputc('\n', g_log) != EOF;
    if (fflush(g_log) == EOF || !ok)
    {
        g_log_failed = 1;
        fputs("ERROR: diagnostic write failed\n", stderr);
    }
}

void logger_info(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    logger_vlog("INFO", fmt, ap);
    va_end(ap);
}

void logger_error(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    logger_vlog("ERROR", fmt, ap);
    va_end(ap);
}
