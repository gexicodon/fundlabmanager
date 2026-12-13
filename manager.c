#include <stddef.h>
#include <stdlib.h>
#include "manager.h"

size_t get_sorted_list_allocator_meta_size() {
    return sizeof(allocator_context) + sizeof(void *) + sizeof(allocate_implementation) + sizeof(deallocate_implementation) + sizeof(allocator_fit_mode) + sizeof(size_t);
}

// meta
allocator_context *get_sorted_list_allocator_parent_context_addr(allocator_context target_manager) {
    return (allocator_context *)target_manager;
}

void **get_sorted_list_allocator_first_block_addr_addr(allocator_context target_manager) {
    return (void **)(get_sorted_list_allocator_parent_context_addr(target_manager) + 1);
}

allocate_implementation *get_sorted_list_allocator_allocate_impl_addr(allocator_context target_manager) {
    return (allocate_implementation *)(get_sorted_list_allocator_first_block_addr_addr(target_manager) + 1);
}

deallocate_implementation *get_sorted_list_allocator_deallocate_impl_addr(allocator_context target_manager) {
    return (deallocate_implementation *)(get_sorted_list_allocator_allocate_impl_addr(target_manager) + 1);
}

allocator_fit_mode *get_sorted_list_allocator_fit_mode_addr(allocator_context target_manager) {
    return (allocator_fit_mode *)(get_sorted_list_allocator_deallocate_impl_addr(target_manager) + 1);
}

size_t *get_sorted_list_allocator_full_size(allocator_context target_manager) {
    return (size_t *)(get_sorted_list_allocator_fit_mode_addr(target_manager) + 1);
}

// ancillary block

size_t get_ancillary_block_meta_size() {
    return sizeof(size_t) + sizeof(void *);
}

size_t *get_ancillary_block_size_addr(allocator_block block) {
    return(size_t *)(block);
}

void **get_ancillary_block_next_block_addr_addr(allocator_block block) {
    return (void **)(get_ancillary_block_size_addr(block) + 1);
}

// occupied block

size_t get_occupied_block_meta_size() {
    return sizeof(size_t) + sizeof(void *);
}

size_t *get_occupied_block_size_addr(allocator_block block) {
    return (size_t *)(block);
}


allocator_context *get_occupied_block_owning_allocator(allocator_block block) {
    return (allocator_context *)(get_occupied_block_size_addr(block) + 1);
}

int allocator_init(allocator_context init_context, allocator_context *to_init, allocate_implementation allocate, deallocate_implementation deallocate, size_t available_space_size, allocator_fit_mode initial_fit_mode) {
    allocator_context allocator_placement;

    if (to_init == NULL) {
        return 1;
    }

    if (allocate == NULL) {
        return 2;
    }

    if (deallocate == NULL) {
        return 3;
    }

    if (available_space_size < get_ancillary_block_meta_size()) {
        return 4;
    }

    if (initial_fit_mode < 0 || initial_fit_mode > 2) {
        return 5;
    }

    if ((allocator_placement = (init_context == NULL
        ? malloc(available_space_size + get_sorted_list_allocator_meta_size())
        : (*((allocate_implementation *)((char *)init_context + sizeof(allocator_context) + sizeof(void *))))(init_context, available_space_size + get_sorted_list_allocator_meta_size()))) == NULL)
    {
        return 6;
    }

    *get_sorted_list_allocator_parent_context_addr(allocator_placement) = init_context;
    *get_sorted_list_allocator_first_block_addr_addr(allocator_placement) = ((char *)allocator_placement) + get_sorted_list_allocator_meta_size();
    *get_sorted_list_allocator_allocate_impl_addr(allocator_placement) = allocate;
    *get_sorted_list_allocator_deallocate_impl_addr(allocator_placement) = deallocate;
    *get_sorted_list_allocator_fit_mode_addr(allocator_placement) = initial_fit_mode;
    *get_sorted_list_allocator_full_size(allocator_placement) = available_space_size;

    *get_ancillary_block_size_addr(*get_sorted_list_allocator_first_block_addr_addr(allocator_placement)) = available_space_size - get_ancillary_block_meta_size();
    *get_ancillary_block_next_block_addr_addr(*get_sorted_list_allocator_first_block_addr_addr(allocator_placement)) = NULL;

    *to_init = allocator_placement;

    return 0;
}

int allocator_deinit(allocator_context *to_deinit) {
    allocator_context parent;

    if (to_deinit == NULL) {
        return 1;
    }

    parent = *get_sorted_list_allocator_parent_context_addr(*to_deinit);

    if (parent == NULL) {
        free(*to_deinit);
    } else {
        allocator_free(parent, to_deinit);
    }

    return 0;
}

int allocator_malloc(allocator_context context, size_t block_size, allocator_block *result_target) {
    if (context == NULL) {
        return 1;
    }

    if (result_target == NULL) {
        return 2;
    }

    *result_target = (*get_sorted_list_allocator_allocate_impl_addr(context))(context, block_size);

    return 0;
}

int allocator_free(allocator_context context, allocator_block *to_deallocate) {
    if (context == NULL) {
        return 1;
    }

    if (to_deallocate == NULL) {
        return 2;
    }

    (*get_sorted_list_allocator_deallocate_impl_addr(context))(context, *to_deallocate);
    *to_deallocate = NULL;

    return 0;
}

int allocator_dump(
    allocator_context const custom_manager,
    void (*block_dump_callback)(
        allocator_context const *custom_manager,
        void const *block_local_address_shift,
        size_t block_size,
        allocator_block_state block_state)) {
    allocator_block current_from_ancillary_list;
    allocator_block current_from_all_list;
    size_t current_block_size;

    if (custom_manager == NULL) {
        return 1;
    }

    if (block_dump_callback == NULL) {
        return 2;
    }

    current_from_ancillary_list = *get_sorted_list_allocator_first_block_addr_addr(custom_manager);
    current_from_all_list = (char *)custom_manager + get_sorted_list_allocator_meta_size();

    while (current_from_all_list != (char*)custom_manager + get_sorted_list_allocator_meta_size() + *get_sorted_list_allocator_full_size(custom_manager)) {
        current_block_size = *get_ancillary_block_size_addr(current_from_all_list);
        block_dump_callback(custom_manager,(void *)((char *)current_from_all_list - ((char *)custom_manager + get_sorted_list_allocator_meta_size())),current_block_size,current_from_all_list == current_from_ancillary_list
            ? ALLOCATOR_BLOCK_STATE_ANCILLARY
            : ALLOCATOR_BLOCK_STATE_OCCUPIED);


        if (current_from_all_list == current_from_ancillary_list) {
            current_from_ancillary_list = *get_ancillary_block_next_block_addr_addr(current_from_ancillary_list);
        }

        current_from_all_list = (char *)current_from_all_list + get_occupied_block_meta_size() + current_block_size;
    }

    return 0;
}

int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set) {
    if (target == NULL) {
        return 1;
    }

    if (to_set != ALLOCATOR_FIT_MODE_FIRST
        && to_set != ALLOCATOR_FIT_MODE_BEST
        && to_set != ALLOCATOR_FIT_MODE_WORST) {
        return 2;
    }

    *get_sorted_list_allocator_fit_mode_addr(target) = to_set;

    return 0;
}

void *allocator_sorted_list_allocate(void *buffer, size_t block_size) {
    allocator_context context = (allocator_context)buffer;
    void *current = *get_sorted_list_allocator_first_block_addr_addr(context);
    void *previous = NULL;
    allocator_block to_allocate_from = NULL;
    allocator_block *previous_for_to_allocate_from = NULL;
    allocator_fit_mode fit_mode = *get_sorted_list_allocator_fit_mode_addr(context);
    void *after_cut_block;

    while (current != NULL) {
        if (*get_ancillary_block_size_addr(current) >= block_size) {
            if (fit_mode == ALLOCATOR_FIT_MODE_FIRST
                || (fit_mode == ALLOCATOR_FIT_MODE_BEST && (to_allocate_from == NULL || *get_ancillary_block_size_addr(current) < *get_ancillary_block_size_addr(to_allocate_from)))
                || (fit_mode == ALLOCATOR_FIT_MODE_WORST && (to_allocate_from == NULL || *get_ancillary_block_size_addr(current) > *get_ancillary_block_size_addr(to_allocate_from))))
            {
                to_allocate_from = current;
                previous_for_to_allocate_from = previous;

                if (fit_mode == ALLOCATOR_FIT_MODE_FIRST) {
                    break;
                }
            }
        }

        previous = current;
        current = *get_ancillary_block_next_block_addr_addr(current);
    }

    if (to_allocate_from == NULL) {
        return NULL;
    }

    if (*get_ancillary_block_size_addr(to_allocate_from) - block_size < get_ancillary_block_meta_size()) {
        block_size = *get_ancillary_block_size_addr(to_allocate_from);
    }

    if (block_size == *get_ancillary_block_size_addr(to_allocate_from)) {
        *(previous_for_to_allocate_from == NULL ? get_sorted_list_allocator_first_block_addr_addr(context) : get_ancillary_block_next_block_addr_addr(previous_for_to_allocate_from)) = *get_ancillary_block_next_block_addr_addr(to_allocate_from);

    } else {
        after_cut_block = (char *)to_allocate_from + get_occupied_block_meta_size() + block_size;
        *get_ancillary_block_size_addr(after_cut_block) = *get_ancillary_block_size_addr(to_allocate_from) - get_ancillary_block_meta_size() - block_size;
        *get_ancillary_block_next_block_addr_addr(after_cut_block) = *get_ancillary_block_next_block_addr_addr(to_allocate_from);

        *(previous_for_to_allocate_from == NULL
            ? get_sorted_list_allocator_first_block_addr_addr(context)
            : get_ancillary_block_next_block_addr_addr(previous_for_to_allocate_from)) = after_cut_block;
    }

    *get_occupied_block_size_addr(to_allocate_from) = block_size;
    *get_occupied_block_owning_allocator(to_allocate_from) = context;

    return (void *)((char *)to_allocate_from + get_occupied_block_meta_size());
}

void allocator_sorted_list_deallocate(void *buffer, void *to_deallocate) {
    allocator_context context;
    allocator_block block;
    allocator_block current = NULL;
    allocator_block previous = NULL;

    if (buffer == NULL || to_deallocate == NULL) {
        return;
    }

    context = (allocator_context)buffer;
    block = (allocator_block)to_deallocate;

    if ((char *)to_deallocate < (char *)context + get_sorted_list_allocator_meta_size() + get_ancillary_block_meta_size() || (char *)to_deallocate > (char *)context + get_sorted_list_allocator_meta_size() + *get_sorted_list_allocator_full_size(context)) {
        return;
    }

    block = (void *)((char *)block - get_occupied_block_meta_size());
    current = *get_sorted_list_allocator_first_block_addr_addr(context);

    if (*get_occupied_block_owning_allocator(block) != context) {
        return;
    }

    while (current != NULL) {
        if (current > block) {
            break;
        }

        previous = current;
        current = *get_ancillary_block_next_block_addr_addr(current);
    }

    if (current == NULL) {
        *get_ancillary_block_next_block_addr_addr(block) = NULL;
    } else {
        if ((char *)block + get_occupied_block_meta_size() + *get_occupied_block_size_addr(block) == current) {

            *get_ancillary_block_next_block_addr_addr(block) = *get_ancillary_block_next_block_addr_addr(current);
            *get_ancillary_block_size_addr(block) += (*get_ancillary_block_size_addr(current) + get_ancillary_block_meta_size());

        } else {
            *get_ancillary_block_next_block_addr_addr(block) = current;
        }
    }

    if (previous == NULL) {
        *get_sorted_list_allocator_first_block_addr_addr(context) = block;
    } else {
        if ((char *)previous + get_ancillary_block_meta_size() + *get_ancillary_block_size_addr(previous) == block) {
            *get_ancillary_block_next_block_addr_addr(previous) = *get_ancillary_block_next_block_addr_addr(block);
            *get_ancillary_block_size_addr(previous) += (*get_ancillary_block_size_addr(block) + get_ancillary_block_meta_size());
        }
        else {
            *get_ancillary_block_next_block_addr_addr(previous) = block;
        }
    }
}