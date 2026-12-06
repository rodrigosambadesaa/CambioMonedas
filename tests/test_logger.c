#include "logger.h"
#include "logger_escape_contract.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (!logger_escape_contract())
        return 4;

    if (argc != 2 || !logger_init(argv[1]))
        return 1;

    logger_info("%s%c%s", "first\r\nforged", 0, "\tend");
    logger_error("value=%d; %s", 42, "plain");
    logger_info("");
    logger_info("%s", "Unicode: \xc2\x85\xc2\x9f\xe2\x80\xa8\xe2\x80\xa9\xc3\xa9");
    logger_close();

    FILE *input = fopen(argv[1], "rb");
    if (!input)
        return 2;

    char line[256];
    const char *expected[] = {"INFO: first\\r\\nforged??end", "ERROR: value=42; plain", "INFO: ",
                              "INFO: Unicode: ????\xc3\xa9"};
    int ok = 1;
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i)
    {
        if (!fgets(line, sizeof(line), input))
        {
            ok = 0;
            break;
        }
        line[strcspn(line, "\r\n")] = 0;
        if (strcmp(line, expected[i]) != 0)
            ok = 0;
    }
    if (fgetc(input) != EOF || ferror(input))
        ok = 0;
    fclose(input);
    return ok ? 0 : 3;
}
