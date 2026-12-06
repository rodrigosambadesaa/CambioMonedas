#include "csv_io.h"
#include "csv_field_escape.h"
#include <stdio.h>
#include <string.h>

static int csv_file_sink(void *context, const char *bytes, size_t length)
{
    return fwrite(bytes, 1, length, (FILE *)context) == length;
}

static int csv_write_field(FILE *fp, const char *field)
{
    return field && csv_escape_field(field, strlen(field), csv_file_sink, fp);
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
