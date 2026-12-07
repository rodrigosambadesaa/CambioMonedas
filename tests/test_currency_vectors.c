#include "moneda_gestion.h"
#include <assert.h>

static BigIntArray view(BigInt *items, size_t length)
{
    BigIntArray result = {0};
    result.items = items;
    result.len = length;
    return result;
}

int main(void)
{
    BigInt denominations[] = {{(char *)"5"}, {(char *)"3"}, {(char *)"1"}};
    BigInt stock[] = {{(char *)"4"}, {(char *)"2"}, {(char *)"0"}};
    BigIntArray d = view(denominations, 3);
    BigIntArray s = view(stock, 3);

    assert(validar_vectores_moneda(&d, &s));

    stock[2].digits = (char *)"-1";
    assert(!validar_vectores_moneda(&d, &s));
    stock[2].digits = (char *)"01";
    assert(!validar_vectores_moneda(&d, &s));
    stock[2].digits = (char *)"0";

    denominations[2].digits = (char *)"3";
    assert(!validar_vectores_moneda(&d, &s));
    denominations[2].digits = (char *)"0";
    assert(!validar_vectores_moneda(&d, &s));
    denominations[2].digits = (char *)"1";

    BigIntArray short_stock = view(stock, 2);
    assert(!validar_vectores_moneda(&d, &short_stock));
    assert(!validar_vectores_moneda(NULL, &s));
    assert(!validar_vectores_moneda(&d, NULL));
    return 0;
}
