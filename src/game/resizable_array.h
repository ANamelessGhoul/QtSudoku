#ifndef RESIZABLE_ARRAY_H
#define RESIZABLE_ARRAY_H

#include <stdlib.h>
#include <assert.h>

// struct Array
// {
//     size_t count;
//     size_t capacity;
//     void* items;
// };

#define RA_INIT_CAPACITY 32

#define RA_MEMBERS(type) \
    size_t count;    \
    size_t capacity; \
    type* items;     

#define ra_append(ra, item) ra_grow(ra, sizeof(*(ra)->items)); (ra)->items[(ra)->count++] = (item);

#define ra_grow(ra, item_size)                                                           \
    do {                                                                                 \
        if ((ra)->count >= (ra)->capacity) {                                             \
            (ra)->capacity = (ra)->capacity == 0 ? RA_INIT_CAPACITY : (ra)->capacity*2;  \
            (ra)->items = realloc((ra)->items, (ra)->capacity*(item_size));     \
            assert((ra)->items != NULL && "Could not allocate memory");                  \
        }                                                                                \
    } while (0)

// Append several items to a dynamic array
#define ra_append_many(ra, new_items, new_items_count)                                      \
    do {                                                                                    \
        if ((ra)->count + new_items_count > (ra)->capacity) {                               \
            if ((ra)->capacity == 0) {                                                      \
                (ra)->capacity = RA_INIT_CAPACITY;                                          \
            }                                                                               \
            while ((ra)->count + new_items_count > (ra)->capacity) {                        \
                (ra)->capacity *= 2;                                                        \
            }                                                                               \
            (ra)->items = realloc((ra)->items, (ra)->capacity*sizeof(*(ra)->items));        \
            assert((ra)->items != NULL && "Could not allocate memory");                     \
        }                                                                                   \
        memcpy((ra)->items + (ra)->count, new_items, new_items_count*sizeof(*(ra)->items)); \
        (ra)->count += new_items_count;                                                     \
    } while (0)

// Allocate memory for several items to a dynamic array without assigning them a value. Can only reserve more
#define ra_reserve(ra, reserved_items_count)                                      \
    do {                                                                          \
        (ra)->capacity += reserved_items_count;                                   \
        (ra)->items = realloc((ra)->items, (ra)->capacity*sizeof(*(ra)->items));  \
        assert((ra)->items != NULL && "Could not allocate memory");               \
    } while (0)


#define ra_free(ra)           \
    do {                      \
        (ra)->count = 0;      \
        (ra)->capacity = 0;   \
        free((ra)->items);    \
        (ra)->items = NULL;   \
    } while (0)

#endif // RESIZABLE_ARRAY_H