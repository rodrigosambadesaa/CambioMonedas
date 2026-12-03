#include "csv_io.h"
#include <stdio.h>
#include <string.h>

/* RFC 4180 field escaping: quotes within a quoted field are doubled.
 * Plain fields retain the historical output representation. */
static int csv_write_field(FILE *fp, const char *field)
{
    if (!field)
        return 0;
    if (!strpbrk(field, ",\"\r\n"))
        return fputs(field, fp) != EOF;

    if (fputc('"', fp) == EOF)
        return 0;
    for (const char *p = field; *p; ++p)
    {
        if (*p == '"' && fputc('"', fp) == EOF)
            return 0;
        if (fputc((unsigned char)*p, fp) == EOF)
            return 0;
    }
    return fputc('"', fp) != EOF;
}

int csv_write_row(FILE *fp, const char **cols, size_t ncols)
{
    if (!fp || !cols)
        return 0;
    for (size_t i = 0; i < ncols; ++i)
        if (!cols[i])
            return 0;
    for (size_t i = 0; i < ncols; ++i)
    {
        if (i && fputc(',', fp) == EOF)
            return 0;
        if (!csv_write_field(fp, cols[i]))
            return 0;
    }
    return fputc('\n', fp) != EOF;
}
