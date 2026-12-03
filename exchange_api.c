#include "exchange_api.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

/* funcion normalize_currency_token: contiene la logica principal de esta operacion. */
static void normalize_currency_token(const char *input, char *output, size_t output_size)
{
    size_t i = 0;
    size_t j = 0;

    /* if: comprueba output == NULL || output_size == 0 antes de ejecutar esta rama. */
    if (output == NULL || output_size == 0)
        return;

    output[0] = '\0';
    /* if: comprueba input == NULL antes de ejecutar esta rama. */
    if (input == NULL)
        return;

    /* while: repite el bloque mientras se cumpla input[i] != '\0' && j + 1 < output_size. */
    while (input[i] != '\0' && j + 1 < output_size)
    {
        unsigned char c = (unsigned char)input[i];

        /* if: comprueba c == 0xC3 && input[i + 1] != '\0' antes de ejecutar esta rama. */
        if (c == 0xC3 && input[i + 1] != '\0')
        {
            unsigned char s = (unsigned char)input[i + 1];
            char replacement = '\0';

            /* if: comprueba s == 0xA1 || s == 0x81 antes de ejecutar esta rama. */
            if (s == 0xA1 || s == 0x81)
                replacement = 'a';
            /* if: comprueba s == 0xA9 || s == 0x89 antes de continuar con esta alternativa. */
            else if (s == 0xA9 || s == 0x89)
                replacement = 'e';
            /* if: comprueba s == 0xAD || s == 0x8D antes de continuar con esta alternativa. */
            else if (s == 0xAD || s == 0x8D)
                replacement = 'i';
            /* if: comprueba s == 0xB3 || s == 0x93 antes de continuar con esta alternativa. */
            else if (s == 0xB3 || s == 0x93)
                replacement = 'o';
            /* if: comprueba s == 0xBA || s == 0x9A || s == 0xBC || s == 0x9C antes de continuar con esta alternativa. */
            else if (s == 0xBA || s == 0x9A || s == 0xBC || s == 0x9C)
                replacement = 'u';
            /* if: comprueba s == 0xB1 || s == 0x91 antes de continuar con esta alternativa. */
            else if (s == 0xB1 || s == 0x91)
                replacement = 'n';

            /* if: comprueba replacement != '\0' antes de ejecutar esta rama. */
            if (replacement != '\0')
            {
                output[j++] = replacement;
                i += 2;
                continue;
            }
        }

        /* if: comprueba c == ' ' || c == '-' antes de ejecutar esta rama. */
        if (c == ' ' || c == '-')
            output[j++] = '_';
        else
            output[j++] = (char)tolower(c);
        i++;
    }

    output[j] = '\0';
}

/* funcion currency_to_iso_code: contiene la logica principal de esta operacion. */
static int currency_to_iso_code(const char *input, char *output, size_t output_size)
{
    char normalized[64];

    /* if: comprueba output == NULL || output_size < 4 antes de ejecutar esta rama. */
    if (output == NULL || output_size < 4)
        return 0;

    normalize_currency_token(input, normalized, sizeof(normalized));
    /* if: comprueba normalized[0] == '\0' antes de ejecutar esta rama. */
    if (normalized[0] == '\0')
        return 0;

    /* if: comprueba strcmp(normalized, "eur") == 0 || strcmp(normalized, "euro") == 0 ||... antes de ejecutar esta rama. */
    if (strcmp(normalized, "eur") == 0 || strcmp(normalized, "euro") == 0 || strcmp(normalized, "euros") == 0)
        strncpy(output, "EUR", output_size);
    /* if: comprueba strcmp(normalized, "usd") == 0 || strcmp(normalized, "us") == 0 || antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "usd") == 0 || strcmp(normalized, "us") == 0 ||
             strcmp(normalized, "dolar") == 0 || strcmp(normalized, "dolares") == 0 ||
             strcmp(normalized, "dollar") == 0 || strcmp(normalized, "dollars") == 0)
        strncpy(output, "USD", output_size);
    /* if: comprueba strcmp(normalized, "jpy") == 0 || strcmp(normalized, "yen") == 0 || s... antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "jpy") == 0 || strcmp(normalized, "yen") == 0 || strcmp(normalized, "yenes") == 0)
        strncpy(output, "JPY", output_size);
    /* if: comprueba strcmp(normalized, "gbp") == 0 || strcmp(normalized, "libra") == 0 || antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "gbp") == 0 || strcmp(normalized, "libra") == 0 ||
             strcmp(normalized, "libras") == 0 || strcmp(normalized, "pound") == 0 ||
             strcmp(normalized, "pounds") == 0)
        strncpy(output, "GBP", output_size);
    /* if: comprueba strcmp(normalized, "chf") == 0 || strcmp(normalized, "franco_suizo")... antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "chf") == 0 || strcmp(normalized, "franco_suizo") == 0 ||
             strcmp(normalized, "francos_suizos") == 0)
        strncpy(output, "CHF", output_size);
    /* if: comprueba strcmp(normalized, "cad") == 0 || strcmp(normalized, "dolar_canadiens... antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "cad") == 0 || strcmp(normalized, "dolar_canadiense") == 0 ||
             strcmp(normalized, "dolares_canadienses") == 0)
        strncpy(output, "CAD", output_size);
    /* if: comprueba strcmp(normalized, "aud") == 0 || strcmp(normalized, "dolar_australia... antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "aud") == 0 || strcmp(normalized, "dolar_australiano") == 0 ||
             strcmp(normalized, "dolares_australianos") == 0)
        strncpy(output, "AUD", output_size);
    /* if: comprueba strcmp(normalized, "cny") == 0 || strcmp(normalized, "rmb") == 0 || antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "cny") == 0 || strcmp(normalized, "rmb") == 0 ||
             strcmp(normalized, "yuan_chino") == 0 || strcmp(normalized, "yuanes_chinos") == 0)
        strncpy(output, "CNY", output_size);
    /* if: comprueba strcmp(normalized, "mxn") == 0 || strcmp(normalized, "peso_mexicano")... antes de continuar con esta alternativa. */
    else if (strcmp(normalized, "mxn") == 0 || strcmp(normalized, "peso_mexicano") == 0 ||
             strcmp(normalized, "pesos_mexicanos") == 0)
        strncpy(output, "MXN", output_size);
    /* if: comprueba strlen(normalized) == 3 antes de continuar con esta alternativa. */
    else if (strlen(normalized) == 3 &&
             strspn(normalized, "abcdefghijklmnopqrstuvwxyz") == 3)
    {
        output[0] = (char)toupper((unsigned char)normalized[0]);
        output[1] = (char)toupper((unsigned char)normalized[1]);
        output[2] = (char)toupper((unsigned char)normalized[2]);
        output[3] = '\0';
    }
    else
    {
        return 0;
    }

    output[output_size - 1] = '\0';
    return 1;
}


/*
 * Lightweight HTTP client to fetch exchange rates.
 *
 * This implementation prefers libcurl when available. If libcurl is not
 * available at compile time, it falls back to a minimal builtin stub that
 * reads rates from a local file `rates_stub.json` if present.
 *
 * To keep changes small and portable, the compile-time option
 * `USE_LIBCURL` enables libcurl usage and the Makefile/CI must link with -lcurl.
 */

/* Parse the whole bounded flat JSON document. Spans refer to the original
 * bytes, so decimal rates never pass through floating-point arithmetic.
 * Only plain ASCII strings and JSON numbers are supported, as in C++.
 */
#define RATE_DOCUMENT_MAX 16384
typedef struct {
    const char *begin;
    size_t length;
} RateSpan;

typedef struct {
    RateSpan key, value;
    int quoted;
} RateField;

typedef struct {
    const char *cursor, *end;
} RateParser;

static int rate_digit(char c)
{
    return c >= '0' && c <= '9';
}

static void rate_space(RateParser *p)
{
    while (p->cursor < p->end &&
           (*p->cursor == ' ' || *p->cursor == '\t' ||
            *p->cursor == '\r' || *p->cursor == '\n'))
        ++p->cursor;
}

static int rate_take(RateParser *p, char expected)
{
    rate_space(p);
    if (p->cursor == p->end || *p->cursor != expected)
        return 0;
    ++p->cursor;
    return 1;
}

static int rate_string(RateParser *p, RateSpan *span)
{
    if (!rate_take(p, '"'))
        return 0;
    span->begin = p->cursor;
    while (p->cursor < p->end)
    {
        unsigned char c = (unsigned char)*p->cursor++;
        if (c == '"')
        {
            span->length = (size_t)(p->cursor - span->begin - 1);
            return 1;
        }
        if (c < 32 || c >= 127 || c == '\\')
            return 0;
    }
    return 0;
}

static int rate_number(RateParser *p, RateSpan *span)
{
    rate_space(p);
    span->begin = p->cursor;
    if (p->cursor < p->end && *p->cursor == '-')
        ++p->cursor;
    if (p->cursor == p->end || !rate_digit(*p->cursor))
        return 0;
    if (*p->cursor == '0')
        ++p->cursor;
    else
        while (p->cursor < p->end && rate_digit(*p->cursor))
            ++p->cursor;
    if (p->cursor < p->end && *p->cursor == '.')
    {
        ++p->cursor;
        const char *fraction = p->cursor;
        while (p->cursor < p->end && rate_digit(*p->cursor))
            ++p->cursor;
        if (p->cursor == fraction)
            return 0;
    }
    if (p->cursor < p->end && (*p->cursor == 'e' || *p->cursor == 'E'))
    {
        ++p->cursor;
        if (p->cursor < p->end && (*p->cursor == '+' || *p->cursor == '-'))
            ++p->cursor;
        const char *exponent = p->cursor;
        while (p->cursor < p->end && rate_digit(*p->cursor))
            ++p->cursor;
        if (p->cursor == exponent)
            return 0;
    }
    span->length = (size_t)(p->cursor - span->begin);
    return 1;
}

static int rate_span_equals(RateSpan span, const char *text)
{
    return span.length == strlen(text) &&
           memcmp(span.begin, text, span.length) == 0;
}

static int rate_compare_keys(const void *left, const void *right)
{
    const RateField *a = left, *b = right;
    size_t common = a->key.length < b->key.length ? a->key.length : b->key.length;
    int cmp = memcmp(a->key.begin, b->key.begin, common);
    if (cmp != 0)
        return cmp;
    return (a->key.length > b->key.length) - (a->key.length < b->key.length);
}

static int rate_parse_object(const char *json, size_t length,
                             RateField **fields_out, size_t *count_out)
{
    if (!json || !length || length > RATE_DOCUMENT_MAX)
        return 0;
    /* Even the shortest member consumes at least four bytes: "":0.
       This upper bound cannot overflow for the bounded document. */
    size_t capacity = length / 4 + 1, count = 0;
    RateField *fields = calloc(capacity, sizeof(*fields));
    if (!fields)
        return 0;

    RateParser p = {json, json + length};
    if (!rate_take(&p, '{'))
        goto invalid;
    if (!rate_take(&p, '}'))
    {
        for (;;)
        {
            if (count == capacity ||
                !rate_string(&p, &fields[count].key) || !rate_take(&p, ':'))
                goto invalid;
            rate_space(&p);
            if (p.cursor < p.end && *p.cursor == '"')
            {
                fields[count].quoted = 1;
                if (!rate_string(&p, &fields[count].value))
                    goto invalid;
            }
            else if (!rate_number(&p, &fields[count].value))
                goto invalid;
            ++count;
            if (rate_take(&p, '}'))
                break;
            if (!rate_take(&p, ','))
                goto invalid;
        }
    }
    rate_space(&p);
    if (p.cursor != p.end)
        goto invalid;

    /* Sort once rather than comparing every key against every other key. */
    qsort(fields, count, sizeof(*fields), rate_compare_keys);
    for (size_t n = 1; n < count; ++n)
        if (rate_compare_keys(&fields[n - 1], &fields[n]) == 0)
            goto invalid;
    *fields_out = fields;
    *count_out = count;
    return 1;

invalid:
    free(fields);
    return 0;
}

static const RateField *rate_find(const RateField *fields, size_t count,
                                  const char *name)
{
    for (size_t i = 0; i < count; ++i)
        if (rate_span_equals(fields[i].key, name))
            return &fields[i];
    return NULL;
}

static int rate_copy_decimal(const RateField *field, int exponent_allowed,
                              char *output, size_t capacity)
{
    if (!field || field->quoted || !output || !capacity ||
        field->value.length >= capacity ||
        field->value.length > (exponent_allowed ? 128u : 120u))
        return 0;
    char candidate[129];
    memcpy(candidate, field->value.begin, field->value.length);
    candidate[field->value.length] = '\0';
    if (!exponent_allowed && strpbrk(candidate, "eE"))
        return 0;
    BigInt checked = {0};
    int valid = convert_cents_decimal("0", candidate, &checked);
    bigint_free(&checked);
    if (!valid)
        return 0;
    memcpy(output, candidate, field->value.length + 1);
    return 1;
}

int parse_reference_rate_json(const char *json, size_t length,
                              const char *from, const char *to,
                              char *output, size_t capacity)
{
    RateField *fields = NULL;
    size_t count = 0;
    if (!from || !to || !rate_parse_object(json, length, &fields, &count))
        return 0;
    const RateField *base = rate_find(fields, count, "base");
    const RateField *quote = rate_find(fields, count, "quote");
    const RateField *rate = rate_find(fields, count, "rate");
    int ok = base && quote && base->quoted && quote->quoted &&
             rate_span_equals(base->value, from) &&
             rate_span_equals(quote->value, to) &&
             rate_copy_decimal(rate, 1, output, capacity);
    free(fields);
    return ok;
}

#if defined(USE_LIBCURL)
#include <curl/curl.h>

struct memchunk
{
    char *data;
    size_t size;
};

/* funcion write_cb: contiene la logica principal de esta operacion. */
static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *userdata)
{
    size_t realsize = size * nmemb;
    struct memchunk *m = (struct memchunk *)userdata;
    if (size && realsize / size != nmemb) return 0;
    if (realsize > 16384 || m->size > 16384 - realsize) return 0;
    char *tmp = realloc(m->data, m->size + realsize + 1);
    /* if: comprueba !tmp antes de ejecutar esta rama. */
    if (!tmp)
        return 0;
    m->data = tmp;
    memcpy(&(m->data[m->size]), ptr, realsize);
    m->size += realsize;
    m->data[m->size] = '\0';
    return realsize;
}

/* funcion fetch_exchange_rate: contiene la logica principal de esta operacion. */
static int fetch_remote_decimal_rate(const char *from_code, const char *to_code,
                                     char *text_out, size_t output_size)
{
    CURL *curl = curl_easy_init();
    /* if: comprueba !curl antes de ejecutar esta rama. */
    if (!curl)
        return 0;

    char url[256];
    /* Frankfurter v2 serves reference rates without API credentials. */
    snprintf(url, sizeof(url), "https://api.frankfurter.dev/v2/rate/%s/%s", from_code, to_code);

    struct memchunk chunk = {0};
    CURLcode res;

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "ProgVoraz/1.0");

    res = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    if (res != CURLE_OK || status != 200 || !chunk.data)
    {
        curl_easy_cleanup(curl);
        free(chunk.data);
        return 0;
    }

    int verified = parse_reference_rate_json(chunk.data, chunk.size, from_code, to_code,
                                             text_out, output_size);

    curl_easy_cleanup(curl);
    free(chunk.data);

    if (!verified)
        return 0;

    return 1;
}

#endif


/* The test-rate path preserves decimal digits instead of traversing a double. */
static int stub_decimal_text(const char *from, const char *to,
                             char *output, size_t capacity)
{
    char key[32], content[RATE_DOCUMENT_MAX + 1];
    FILE *input = fopen("rates_stub.json", "rb");
    if (!input)
        return 0;
    size_t bytes = fread(content, 1, sizeof(content), input);
    int read_error = ferror(input);
    if (fclose(input) != 0)
        read_error = 1;
    if (bytes > RATE_DOCUMENT_MAX || read_error)
        return 0;
    if (snprintf(key, sizeof(key), "%s_%s", from, to) >= (int)sizeof(key))
        return 0;

    RateField *fields = NULL;
    size_t count = 0;
    if (!rate_parse_object(content, bytes, &fields, &count))
        return 0;
    int ok = rate_copy_decimal(rate_find(fields, count, key), 0, output, capacity);
    free(fields);
    return ok;
}

int fetch_exchange_rate_decimal(const char *from, const char *to,
                                char *text_out, size_t output_size)
{
    char source[8], destination[8];
    if (!text_out || output_size == 0 ||
        !currency_to_iso_code(from, source, sizeof(source)) ||
        !currency_to_iso_code(to, destination, sizeof(destination)))
        return 0;
    if (strcmp(source, destination) == 0) {
        if (output_size < 2) return 0;
        memcpy(text_out, "1", 2);
        return 1;
    }
    const char *mode = getenv("PROGVORAZ_EXCHANGE_SOURCE");
    if (mode && strcmp(mode, "stub") == 0)
        return stub_decimal_text(source, destination, text_out, output_size);
#if defined(USE_LIBCURL)
    if (fetch_remote_decimal_rate(source, destination, text_out, output_size))
        return 1;
#endif
    /* Offline/fallback conversion must also preserve the original digits. */
    return stub_decimal_text(source, destination, text_out, output_size);
}

// Legacy callers explicitly request a double; the exact CLI does not use it.
int fetch_exchange_rate(const char *from, const char *to, double *rate_out)
{
    char text[129];
    char *end = NULL;
    if (!rate_out || !fetch_exchange_rate_decimal(from, to, text, sizeof(text)))
        return 0;
    double rate = strtod(text, &end);
    if (!end || end == text || *end || !isfinite(rate) || rate <= 0.0)
        return 0;
    *rate_out = rate;
    return 1;
}

int convert_cents_decimal(const char *amount_cents, const char *decimal_rate,
                          BigInt *out)
{
    char numerator_text[384], denominator_text[384];
    size_t length = 0;
    long fractional = 0, exponent = 0;
    int dot = 0, have_digit = 0, ok = 0;
    const char *p = decimal_rate;
    BigInt amount = {0}, numerator = {0}, denominator = {0};
    BigInt product = {0}, quotient = {0}, remainder = {0};
    BigInt twice = {0}, two = {0}, one = {0}, rounded = {0};

    if (!amount_cents || !*amount_cents || !out || !decimal_rate || !*decimal_rate ||
        strspn(amount_cents, "0123456789") != strlen(amount_cents))
        return 0;

    /* Enforce JSON number grammar before rational conversion, including
       complete fractional and exponent digits. */
    size_t rate_len = strlen(decimal_rate);
    if (rate_len > 128 || !rate_digit(*decimal_rate)) return 0;
    RateParser parser = {decimal_rate, decimal_rate + rate_len};
    RateSpan numeric;
    if (!rate_number(&parser, &numeric) || parser.cursor != parser.end) return 0;

    /* Decimal numerator / power-of-ten denominator; round half up exactly. */
    while (*p && *p != 'e' && *p != 'E') {
        if (*p == '.' && !dot) { dot = 1; ++p; continue; }
        if (!isdigit((unsigned char)*p) || length >= 120) return 0;
        numerator_text[length++] = *p++;
        if (dot) ++fractional;
        have_digit = 1;
    }
    if (!have_digit) return 0;
    if (*p) {
        char *end = NULL;
        exponent = strtol(p + 1, &end, 10);
        if (end == p + 1 || *end || exponent < -200 || exponent > 200) return 0;
    }
    long scale = fractional - exponent;
    if (scale < -200 || scale > 200) return 0;
    if (scale < 0) {
        for (long i = 0; i < -scale; ++i)
            numerator_text[length++] = '0';
        scale = 0;
    }
    numerator_text[length] = '\0';
    denominator_text[0] = '1';
    for (long i = 0; i < scale; ++i)
        denominator_text[i + 1] = '0';
    denominator_text[scale + 1] = '\0';

    if (!bigint_init(&amount, amount_cents) ||
        !bigint_init(&numerator, numerator_text) ||
        !bigint_init(&denominator, denominator_text) ||
        bigint_is_zero(&numerator) ||
        !bigint_init(&two, "2") || !bigint_init(&one, "1") ||
        !bigint_multiply(&amount, &numerator, &product) ||
        !bigint_divmod(&product, &denominator, &quotient, &remainder) ||
        !bigint_multiply(&remainder, &two, &twice))
        goto cleanup;
    if (bigint_compare(&twice, &denominator) >= 0) {
        if (!bigint_add(&quotient, &one, &rounded)) goto cleanup;
        ok = bigint_set(out, &rounded);
    } else {
        ok = bigint_set(out, &quotient);
    }

cleanup:
    bigint_free(&amount);
    bigint_free(&numerator);
    bigint_free(&denominator);
    bigint_free(&product);
    bigint_free(&quotient);
    bigint_free(&remainder);
    bigint_free(&twice);
    bigint_free(&two);
    bigint_free(&one);
    bigint_free(&rounded);
    return ok;
}
