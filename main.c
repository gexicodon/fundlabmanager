#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "manager.h"
#include "atd.h"

static void dump_callback(allocator_context const *manager,
                          void const *block_local_address_shift,
                          size_t block_size,
                          allocator_block_state block_state) {
    (void)manager;
    printf("[0x%zx|%zu] %s\n",
           (size_t)block_local_address_shift,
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
    linkedList list;

    if (argc != 4) {
        printf("usage: %s <memory_size> <first|best|worst> <filepath>\n", argv[0]);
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


    list_init(&list, context);
    FILE *file = fopen(argv[3], "r");
    if (!file) {
        printf("cannot open file: %s\n", argv[3]);
        list_deinit(&list);
        allocator_deinit(&context);
        return 5;
    }

    char line[256];
    char command[16];
    unsigned int id;
    char name[32];
    char surname[32];
    char birthday[32];

    while (fgets(line, sizeof(line), file) != NULL) {
        if (sscanf(line, "%15s", command) != 1) {
            continue;
        }

        if (strcmp(command, "add") == 0) {
            if (sscanf(line, "%*s %u %31s %31s %31s", &id, name, surname, birthday) == 4) {
                list_push_back(&list, id, name, surname, birthday);
            }
        } else if (strcmp(command, "remove") == 0) {
            if (sscanf(line, "%*s %u", &id) == 1) {
                list_remove_by_id(&list, id);
            }
        }
    }

    fclose(file);

    allocator_dump(context, dump_callback);
    list_print(&list);
    list_sort_by_age(&list);

    list_deinit(&list);
    allocator_free(context, &string_block);
    allocator_free(context, &array_block);
    allocator_deinit(&context);

    return 0;
}
