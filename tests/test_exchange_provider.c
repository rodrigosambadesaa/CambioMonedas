#include "exchange_api.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int parse(const char *text, char *out, size_t capacity)
{
    return parse_reference_rate_json(text, strlen(text), "EUR", "USD", out, capacity);
}

int main(void)
{
    char output[129] = "sentinel";
    assert(parse("{\"date\":\"2025-01-01\",\"rate\":1.09e+2,\"quote\":\"USD\",\"base\":\"EUR\"}",
                 output, sizeof(output)));
    assert(strcmp(output, "1.09e+2") == 0);
    const char *invalid[] = {"{\"base\":\"EUR\",\"quote\":\"JPY\",\"rate\":1}",
                             "{\"base\":\"USD\",\"quote\":\"USD\",\"rate\":1}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1,\"rate\":2}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1,\"x\":2,\"x\":3}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1}junk",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":\"1\"}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1e201}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1e-201}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":0}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":-1}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1e}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1,}",
                             "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1,\"meta\":{}}"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        strcpy(output, "sentinel");
        assert(!parse(invalid[i], output, sizeof(output)));
        assert(strcmp(output, "sentinel") == 0);
    }
    const char binary[] = "{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1}\0junk";
    assert(!parse_reference_rate_json(binary, sizeof(binary) - 1, "EUR", "USD", output,
                                      sizeof(output)));
    assert(!parse("{\"base\":\"EUR\",\"quote\":\"USD\",\"rate\":1.09}", output, 2));
    assert(strcmp(output, "sentinel") == 0);
    BigInt result = {0};
    assert(bigint_init(&result, "777"));
    const char *bad_rates[] = {".1", "1.", "01", "1e 2", "1e+", "-1", "0"};
    for (size_t i = 0; i < sizeof(bad_rates) / sizeof(bad_rates[0]); ++i)
    {
        assert(!convert_cents_decimal("100", bad_rates[i], &result));
        assert(strcmp(result.digits, "777") == 0);
    }
    assert(convert_cents_decimal("50", "1.09e0", &result));
    assert(strcmp(result.digits, "55") == 0);
    bigint_free(&result);
    puts("PASS: exact provider parser, structural rejection and unchanged destinations");
    return 0;
}
