#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum allocator_fit_mode {
 ALLOCATOR_FIT_MODE_FIRST,
 ALLOCATOR_FIT_MODE_BEST,
 ALLOCATOR_FIT_MODE_WORST
} allocator_fit_mode;
typedef void *(*allocate_implementation)(void *buffer, size_t block_size);
typedef void (*deallocate_implementation)(void *buffer, void *to_deallocate);
typedef enum allocator_block_state {
 ALLOCATOR_BLOCK_STATE_ANCILLARY,
 ALLOCATOR_BLOCK_STATE_OCCUPIED
} allocator_block_state;
typedef void *allocator_context;
typedef void *allocator_block;  
// typedef void *allocator_block_const;
int allocator_init(allocator_context init_context, allocator_context *to_init,
 allocate_implementation allocate, deallocate_implementation deallocate,
 size_t available_space_size, allocator_fit_mode initial_fit_mode);
int allocator_deinit(allocator_context *to_deinit);
int allocator_malloc(allocator_context context, size_t block_size, allocator_block *result_target);
int allocator_free(allocator_context context, allocator_block *to_deallocate);
int allocator_dump(allocator_context const custom_manager,
 void (*block_dump_callback)(allocator_context const custom_manager,
 void const *block_local_address_shift, size_t block_size,
 allocator_block_state block_state));
int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set);

void print_block(
    allocator_context const manager,
    void const *address,
    size_t size,
    allocator_block_state state)
{
    printf("Address: %p\n", address);
    printf("Size: %zu\n", size);
    printf("State: %d\n", state);
}

static size_t get_ancillary_block_meta_size() {
    return sizeof(size_t) + sizeof(void *);
}

static size_t *get_ancillary_block_size_addr(allocator_block block) {
    return (size_t *)block;
}

static size_t *get_occupied_block_size_addr(allocator_block block) {
    return get_ancillary_block_size_addr(block);
}

static size_t get_occupied_block_meta_size() {
    return get_ancillary_block_meta_size();
}

static allocator_context *get_occupied_block_owning_allocator(allocator_block block) {
    return (allocator_context *) (get_occupied_block_size_addr(block) + 1);
}

static void **get_ancillary_block_next_block_addr_addr(allocator_block block) {
    return (void **)(get_ancillary_block_size_addr(block) + 1);
}


static size_t get_sorted_list_allocator_meta_size() {
    return sizeof(allocator_context) + sizeof(void *) + 
    sizeof(allocate_implementation) 
    + sizeof(deallocate_implementation)
    + sizeof(size_t)
    + sizeof(allocator_fit_mode);
}

static void **get_sorted_list_allocator_first_block_addr(allocator_context target_manager) {
    return (void **) get_sorted_list_allocator_parent_context_addr(target_manager) + 1;
}

static allocate_implementation *get_sorted_list_allocator_allocate_impl_addr(allocator_context target_manager) {
    return (allocate_implementation *)(get_sorted_list_allocator_first_block_addr(target_manager) + 1);
}

static deallocate_implementation *get_sorted_list_allocator_allocate_deimpl_addr(allocator_context target_manager) {
    return (deallocate_implementation *)(get_sorted_list_allocator_allocate_impl_addr(target_manager) + 1);
}

static size_t *get_sorted_list_allocator_available_space_size_addr(
    allocator_context target_manager) {
        return (size_t *) (get_sorted_list_allocator_allocate_deimpl_addr(target_manager) + 1);
}

static allocator_fit_mode *get_sorted_list_allocator_fit_mode_addr(allocator_context target_manager) {
    return (allocator_fit_mode *)(get_sorted_list_allocator_available_space_size_addr(target_manager) + 1);
}

static allocator_context *get_sorted_list_allocator_parent_context_addr(allocator_context target_manager) {
    return (allocator_context *) target_manager;
}

int allocator_init(allocator_context init_context, allocator_context *where_to_init,
 allocate_implementation allocate, deallocate_implementation deallocate,
 size_t available_space_size, allocator_fit_mode initial_fit_mode) {

    void *allocator_placement;
    
    if (where_to_init == NULL) {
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


    if (available_space_size >
        SIZE_MAX - get_sorted_list_allocator_meta_size()) {
        return 7;
    }

    size_t total_size = available_space_size + get_sorted_list_allocator_meta_size();

    if (init_context == NULL) {
        allocator_placement = malloc(total_size);
    } else {
        allocate_implementation parent_allocate =
            *get_sorted_list_allocator_allocate_impl_addr(init_context);

        allocator_placement = parent_allocate(init_context, total_size);
    }

    if (allocator_placement == NULL) {
        return 6;
    }

    *get_sorted_list_allocator_parent_context_addr(allocator_placement) = init_context;
    *get_sorted_list_allocator_first_block_addr(allocator_placement) = (char *) allocator_placement + get_sorted_list_allocator_meta_size();
    *get_sorted_list_allocator_allocate_impl_addr(allocator_placement) = allocate;
    *get_sorted_list_allocator_allocate_deimpl_addr(allocator_placement) = deallocate;
    *get_sorted_list_allocator_available_space_size_addr(allocator_placement) = available_space_size - get_ancillary_block_meta_size();
    *get_sorted_list_allocator_fit_mode_addr(allocator_placement) = initial_fit_mode;
    *get_ancillary_block_next_block_addr_addr(*get_sorted_list_allocator_first_block_addr(allocator_placement)) = NULL;

    *where_to_init = allocator_placement;

    return 0;
}



int main() {

    return 0;
}