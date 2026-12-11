#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "manager.h"

static void dump_callback(allocator_context const manager,
                          void const *block_local_address_shift,
                          size_t block_size,
                          allocator_block_state block_state) {
    (void)manager;
    printf("[%p|%zu] %s\n",
           block_local_address_shift,
           block_size,
           block_state == ALLOCATOR_BLOCK_STATE_OCCUPIED ? "occupied" : "ancillary");
}

static void fill_primes(int *array) {
    static const int primes[25] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47,
        53, 59, 61, 67, 71, 73, 79, 83, 89, 97
    };
    memcpy(array, primes, sizeof(primes));
}

int main(int argc, char **argv) {
    allocator_context context;
    allocator_block string_block;
    allocator_block array_block;
    size_t available_space;
    allocator_fit_mode fit_mode;

    if (argc != 3) {
        printf("usage: %s <memory_size> <first|best|worst>\n", argv[0]);
        return 1;
    }

    available_space = (size_t)strtoul(argv[1], NULL, 10);
    if (available_space == 0) {
        printf("invalid memory size\n");
        return 1;
    }

    if (strcmp(argv[2], "first") == 0) {
        fit_mode = ALLOCATOR_FIT_MODE_FIRST;
    } else if (strcmp(argv[2], "best") == 0) {
        fit_mode = ALLOCATOR_FIT_MODE_BEST;
    } else if (strcmp(argv[2], "worst") == 0) {
        fit_mode = ALLOCATOR_FIT_MODE_WORST;
    } else {
        printf("invalid fit mode\n");
        return 1;
    }

    if (allocator_init(NULL, &context,
                       allocator_sorted_list_allocate,
                       allocator_sorted_list_deallocate,
                       available_space, fit_mode) != 0) {
        return 2;
    }

    if (allocator_malloc(context, strlen("It works!") + 1, &string_block) != 0) {
        allocator_deinit(&context);
        return 3;
    }
    strcpy(string_block, "It works!");
    printf("%s\n", (char *)string_block);

    if (allocator_malloc(context, 25 * sizeof(int), &array_block) != 0) {
        allocator_free(context, &string_block);
        allocator_deinit(&context);
        return 4;
    }
    fill_primes((int *)array_block);

    allocator_dump(context, dump_callback);

    allocator_free(context, &string_block);
    allocator_free(context, &array_block);
    allocator_dump(context, dump_callback);

    allocator_deinit(&context);

    return 0;
}
