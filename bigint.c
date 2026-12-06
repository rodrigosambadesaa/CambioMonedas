#include "bigint_decimal_impl.h"

int bigint_array_create(BigIntArray *arr, size_t len)
{
    BigIntArray staged = {0};

    if (!arr || len == 0 || len > (size_t)ULONG_MAX || len > SIZE_MAX / sizeof(BigInt))
        return 0;

    /* Construct the complete replacement before releasing the caller's
       existing array. Allocation failure must not destroy valid results. */
    crear_bytes(&staged.storage, (unsigned long)len, sizeof(BigInt));
    if (!staged.storage)
        return 0;

    staged.items = (BigInt *)datos(staged.storage);
    if (!staged.items)
    {
        liberar(&staged.storage);
        return 0;
    }
    staged.len = (size_t)tamano(&staged.storage);

    /* calloc initializes every digits pointer to NULL, so cleanup remains
       safe even when initialization stops in the middle of the array. */
    for (size_t i = 0; i < staged.len; ++i)
    {
        if (!bigint_init(&staged.items[i], "0"))
        {
            bigint_array_free(&staged);
            return 0;
        }
    }

    bigint_array_free(arr);
    *arr = staged;
    return 1;
}

int bigint_array_set(BigIntArray *arr, size_t idx, const BigInt *value)
{
    if (arr == NULL || value == NULL || idx >= arr->len)
        return 0;

    return bigint_set(&arr->items[idx], value);
}

/* Existing numbers keep their owned digit buffers on successful resize.
 * Failed growth must preserve length, storage and all previous values.
 */
int bigint_array_resize(BigIntArray *arr, size_t new_len)
{
    if (!arr || new_len > (size_t)ULONG_MAX || new_len > SIZE_MAX / sizeof(BigInt))
        return 0;

    /* A zero-initialized array is a valid empty destination, like C++. */
    if (!arr->storage)
    {
        if (arr->items || arr->len != 0)
            return 0;
        return new_len == 0 || bigint_array_create(arr, new_len);
    }

    const size_t previous = arr->len;
    if (new_len == previous)
        return 1;

    if (new_len < previous)
    {
        /* The vector's shrink path never allocates: it clears discarded
           slots and retains capacity. Release their owned strings first. */
        for (size_t i = new_len; i < previous; ++i)
            bigint_free(&arr->items[i]);
        if (!redimensionar_bytes(arr->storage, (unsigned long)new_len))
            return 0;
        arr->items = (BigInt *)datos(arr->storage);
        arr->len = new_len;
        return 1;
    }

    /* Allocate and initialize the new numbers before moving the vector.
       This preserves the old vector even if a single zero allocation fails,
       while retaining the geometric growth strategy of vector_dinamico. */
    const size_t added = new_len - previous;
    BigInt *tail = calloc(added, sizeof(*tail));
    if (!tail)
        return 0;

    size_t initialized = 0;
    while (initialized < added)
    {
        if (!bigint_init(&tail[initialized], "0"))
            break;
        ++initialized;
    }

    if (initialized != added || !redimensionar_bytes(arr->storage, (unsigned long)new_len))
    {
        for (size_t i = 0; i < initialized; ++i)
            bigint_free(&tail[i]);
        free(tail);
        return 0;
    }

    arr->items = (BigInt *)datos(arr->storage);
    for (size_t i = 0; i < added; ++i)
        arr->items[previous + i] = tail[i];
    arr->len = new_len;
    /* The vector now owns the digits. Release only the temporary slots. */
    free(tail);
    return 1;
}

void bigint_array_free(BigIntArray *arr)
{
    if (arr == NULL)
        return;

    if (arr->items != NULL)
    {
        for (size_t i = 0; i < arr->len; i++)
            bigint_free(&arr->items[i]);
    }

    if (arr->storage != NULL)
    {
        liberar(&arr->storage);
    }
    else if (arr->items != NULL)
    {
        free(arr->items);
    }

    arr->items = NULL;
    arr->len = 0;
    arr->storage = NULL;
}
