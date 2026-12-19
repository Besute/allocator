#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>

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

typedef struct student {
    size_t id;
    char name[11];
    char surname[16];
    char birthday[11];
} student;

typedef struct list_node {
    student data;
    struct list_node *next;
} list_node;

typedef struct singly_linked_list {
    list_node *head;
    list_node *tail;
    size_t size;
    allocator_context context;
} singly_linked_list;

void print_block(
    allocator_context const manager,
    void const *address,
    size_t size,
    allocator_block_state state)
{
    printf("%c%zu|", state == ALLOCATOR_BLOCK_STATE_ANCILLARY
        ? 'A'
        : 'O', size);
}

void print_allocator(allocator_context context)
{
    printf("|");
    allocator_dump(context, print_block);
    printf("\n");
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

static allocator_context *get_sorted_list_allocator_parent_context_addr(allocator_context target_manager) {
    return (allocator_context *) target_manager;
}

static void **get_sorted_list_allocator_first_block_addr(allocator_context target_manager) {
    return (void **) get_sorted_list_allocator_parent_context_addr(target_manager) + 1;
}

static allocate_implementation *get_sorted_list_allocator_allocate_impl_addr(allocator_context target_manager) {
    return (allocate_implementation *)(get_sorted_list_allocator_first_block_addr(target_manager) + 1);
}

static deallocate_implementation *get_sorted_list_allocator_deallocate_impl_addr( allocator_context target_manager) {
    return (deallocate_implementation *) (get_sorted_list_allocator_allocate_impl_addr(target_manager) + 1);
}

static size_t *get_sorted_list_allocator_available_space_size_addr(
    allocator_context target_manager) {
        return (size_t *) (get_sorted_list_allocator_deallocate_impl_addr(target_manager) + 1);
}

static allocator_fit_mode *get_sorted_list_allocator_fit_mode_addr(allocator_context target_manager) {
    return (allocator_fit_mode *)(get_sorted_list_allocator_available_space_size_addr(target_manager) + 1);
}

int allocator_dump(
    allocator_context const custom_manager,
    void (*block_dump_callback)(
        allocator_context const custom_manager,
        void const *block_local_address_shift,
        size_t block_size,
        allocator_block_state block_state))
{
    if (custom_manager == NULL) {
        return 1;
    }

    if (block_dump_callback == NULL) {
        return 2;
    }

    allocator_block current_free = *get_sorted_list_allocator_first_block_addr(custom_manager);

    char *current_block = (char *)custom_manager + get_sorted_list_allocator_meta_size();

    char *end = current_block + *get_sorted_list_allocator_available_space_size_addr(custom_manager);

    while (current_block < end) {
        size_t block_size;
        size_t meta_size;
        allocator_block_state state;

        if (current_block == current_free) {
            state = ALLOCATOR_BLOCK_STATE_ANCILLARY;
            block_size = *get_ancillary_block_size_addr(current_block);
            meta_size = get_ancillary_block_meta_size();
            current_free = *get_ancillary_block_next_block_addr_addr(current_free);
        } else {
            state = ALLOCATOR_BLOCK_STATE_OCCUPIED;
            block_size = *get_occupied_block_size_addr(current_block);
            meta_size = get_occupied_block_meta_size();
        }

        size_t shift = (size_t)(current_block - (char *)custom_manager) + meta_size;

        block_dump_callback(
            custom_manager,
            (void const *)(uintptr_t)shift,
            block_size,
            state
        );

        current_block += meta_size + block_size;
    }

    return 0;
}   


int allocator_malloc(
    allocator_context context,
    size_t block_size,
    allocator_block *result_target)
{
    if (result_target == NULL) {
        return 2;
    }

    if (context == NULL) {
        *result_target = malloc(block_size);
    } else {
        allocate_implementation allocate =
            *get_sorted_list_allocator_allocate_impl_addr(context);

        *result_target = allocate(context, block_size);
    }

    if (*result_target == NULL) {
        return 1;
    }

    return 0;
}

int allocator_free(
    allocator_context context,
    allocator_block *to_deallocate)
{
    if (to_deallocate == NULL) {
        return 2;
    }

    if (*to_deallocate == NULL) {
        return 0;
    }

    if (context == NULL) {
        free(*to_deallocate);
    } else {
        deallocate_implementation deallocate =
            *get_sorted_list_allocator_deallocate_impl_addr(context);

        deallocate(context, *to_deallocate);
    }

    *to_deallocate = NULL;

    return 0;
}

int allocator_deinit(
    allocator_context *to_deinit)
{
    if (to_deinit == NULL) {
        return 1;
    }

    if (*to_deinit == NULL) {
        return 0;
    }

    allocator_context parent =
        *get_sorted_list_allocator_parent_context_addr(*to_deinit);

    return allocator_free(parent, to_deinit);
}

int allocator_set_fit_mode(
    allocator_context target,
    allocator_fit_mode to_set)
{
    if (target == NULL) {
        return 1;
    }

    if (to_set < ALLOCATOR_FIT_MODE_FIRST ||
        to_set > ALLOCATOR_FIT_MODE_WORST) {
        return 2;
    }

    *get_sorted_list_allocator_fit_mode_addr(target) = to_set;

    return 0;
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
    if (initial_fit_mode < ALLOCATOR_FIT_MODE_FIRST || initial_fit_mode > ALLOCATOR_FIT_MODE_WORST) {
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

    allocator_block first_block =
    (char *)allocator_placement + get_sorted_list_allocator_meta_size();

    *get_sorted_list_allocator_parent_context_addr(allocator_placement) = init_context;
    *get_sorted_list_allocator_first_block_addr(allocator_placement) = first_block;
    *get_sorted_list_allocator_allocate_impl_addr(allocator_placement) = allocate;
    *get_sorted_list_allocator_deallocate_impl_addr(allocator_placement) = deallocate;
    *get_sorted_list_allocator_available_space_size_addr(allocator_placement) = available_space_size;
    *get_sorted_list_allocator_fit_mode_addr(allocator_placement) = initial_fit_mode;

    *get_ancillary_block_size_addr(first_block) = available_space_size - get_ancillary_block_meta_size();
    *get_ancillary_block_next_block_addr_addr(first_block) = NULL;

    *where_to_init = allocator_placement;

    return 0;
}


static void *allocator_sorted_list_allocate(void *buffer, size_t block_size) {
    if (buffer == NULL) {
        return NULL;
    }

    allocator_context context = buffer;

    allocator_block current = *get_sorted_list_allocator_first_block_addr(context);

    allocator_block previous = NULL;
    allocator_block selected = NULL;
    allocator_block selected_previous = NULL;

    allocator_fit_mode fit_mode = *get_sorted_list_allocator_fit_mode_addr(context);

    while (current != NULL) {
        size_t current_size = *get_ancillary_block_size_addr(current);

        if (current_size >= block_size) {
            int should_select = 0;

            if (selected == NULL) {
                should_select = 1;
            } else {
                size_t selected_size = *get_ancillary_block_size_addr(selected);

                if (fit_mode == ALLOCATOR_FIT_MODE_BEST) {
                    should_select = current_size < selected_size;
                } else if (fit_mode == ALLOCATOR_FIT_MODE_WORST) {
                    should_select = current_size > selected_size;
                }
            }

            if (should_select) {
                selected = current;
                selected_previous = previous;
            }

            if (fit_mode == ALLOCATOR_FIT_MODE_FIRST) {
                break;
            }
        }

        previous = current;
        current = *get_ancillary_block_next_block_addr_addr(current);
    }

    if (selected == NULL) {
        return NULL;
    }

    size_t selected_size = *get_ancillary_block_size_addr(selected);
    size_t meta_size = get_ancillary_block_meta_size();

    allocator_block next = *get_ancillary_block_next_block_addr_addr(selected);
    allocator_block *link;

    if (selected_previous == NULL) {
        link = get_sorted_list_allocator_first_block_addr(context);
    } else {
        link = get_ancillary_block_next_block_addr_addr(selected_previous);
    }

    if (selected_size - block_size < meta_size) {
        block_size = selected_size;
        *link = next;
    } else {
        allocator_block remaining = (char *) selected + get_occupied_block_meta_size() + block_size;

        *get_ancillary_block_size_addr(remaining) = selected_size - block_size - meta_size;

        *get_ancillary_block_next_block_addr_addr(remaining) = next;

        *link = remaining;
    }

    *get_occupied_block_size_addr(selected) = block_size;
    *get_occupied_block_owning_allocator(selected) = context;

    return (char *) selected + get_occupied_block_meta_size();
}

static void allocator_sorted_list_deallocate(void *buffer, void *to_deallocate) {
   if (buffer == NULL || to_deallocate == NULL) {
        return;
    }
    
    allocator_context context = buffer;

    char *start = (char *)context + get_sorted_list_allocator_meta_size();
    char *end = start + *get_sorted_list_allocator_available_space_size_addr(context);

    if ((uintptr_t)to_deallocate < (uintptr_t)(start + get_occupied_block_meta_size()) 
    || (uintptr_t)to_deallocate > (uintptr_t)end) {
        return;
    }

    allocator_block block = (char *)to_deallocate - get_occupied_block_meta_size();
    if (*get_occupied_block_owning_allocator(block) != context) {
        return;
    }

    allocator_block current = *get_sorted_list_allocator_first_block_addr(context);
    allocator_block previous = NULL;
    while (current != NULL && (char *)current < (char *)block) {
        previous = current;
        current = *get_ancillary_block_next_block_addr_addr(current);
    }

    size_t meta_size = get_ancillary_block_meta_size();
    size_t block_size = *get_occupied_block_size_addr(block);

    char *block_end = (char *)block + meta_size + block_size;
    
    if (current != NULL && block_end == (char *)current) {
        *get_ancillary_block_size_addr(block) += meta_size + *get_ancillary_block_size_addr(current);
        *get_ancillary_block_next_block_addr_addr(block) = *get_ancillary_block_next_block_addr_addr(current);
    } else {
        *get_ancillary_block_next_block_addr_addr(block) = current;
    }

    if (previous == NULL) {
        *get_sorted_list_allocator_first_block_addr(context) = block;
    } else {
        char *previous_end = (char *)previous + meta_size + *get_ancillary_block_size_addr(previous);

        if (previous_end == (char *)block) {
            *get_ancillary_block_size_addr(previous) += meta_size + *get_ancillary_block_size_addr(block);
            *get_ancillary_block_next_block_addr_addr(previous) = *get_ancillary_block_next_block_addr_addr(block);
        } else {
            *get_ancillary_block_next_block_addr_addr(previous) = block;
        }
    }
}

#define MAX_BLOCKS_COUNT 100
#define MIN_BLOCK_SIZE 8
#define MAX_BLOCK_SIZE 67
#define ITERATIONS 10000

void random_test(allocator_context context) {
    allocator_block allocated_blocks[MAX_BLOCKS_COUNT] = {NULL};
    size_t allocated_blocks_count = 0;

    size_t block_idx;
    size_t block_size;
    int status;

    for (size_t iteration = 1; iteration <= ITERATIONS; ++iteration) {
        printf("ITERATION #%06zu: ", iteration);

        switch (rand() % 2) {
            case 0:
                if (allocated_blocks_count == MAX_BLOCKS_COUNT) {
                    printf("Maximum blocks count reached\n");
                    break;
                }
                block_size = rand() % (MAX_BLOCK_SIZE - MIN_BLOCK_SIZE + 1) + MIN_BLOCK_SIZE;
                status = allocator_malloc(
                    context,
                    block_size,
                    &allocated_blocks[allocated_blocks_count]
                );
                if (status == 0) {
                    printf("Allocated %zu bytes\n", block_size);

                    memset(
                        allocated_blocks[allocated_blocks_count],
                        0xAB,
                        block_size
                    );

                    ++allocated_blocks_count;
                } else {
                    printf("Failed to allocate %zu bytes\n", block_size);
                }

                break;

            case 1:
                if (allocated_blocks_count == 0) {
                    printf("No blocks to deallocate\n");
                    break;
                }

                block_idx = rand() % allocated_blocks_count;

                status = allocator_free(context, &allocated_blocks[block_idx]);

                if (status == 0) {
                    printf("Deallocated block #%zu\n", block_idx);

                    allocated_blocks[block_idx] = allocated_blocks[allocated_blocks_count - 1];
                    allocated_blocks[allocated_blocks_count - 1] = NULL;
                    --allocated_blocks_count;
                }

                break;
        }

        print_allocator(context);
    }

    printf("\nDEALLOCATION OF ALL LEFT BLOCKS:\n");

    while (allocated_blocks_count > 0) {
        block_idx = rand() % allocated_blocks_count;

        allocator_free(context, &allocated_blocks[block_idx]);

        allocated_blocks[block_idx] =
            allocated_blocks[allocated_blocks_count - 1];

        allocated_blocks[allocated_blocks_count - 1] = NULL;

        --allocated_blocks_count;

        print_allocator(context);
    }
}

int list_init(singly_linked_list *list, allocator_context context) {
    if (list == NULL) {
        return 1;
    }

    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    list->context = context;

    return 0;
}

int list_push_back(singly_linked_list *list, student const *data) {
    if (list == NULL) {
        return 1;
    }

    if (data == NULL) {
        return 2;
    }

    allocator_block block = NULL;

    int status = allocator_malloc(
        list->context,
        sizeof(list_node),
        &block
    );

    if (status != 0) {
        return 3;
    }

    list_node *new_node = block;

    new_node->data = *data;
    new_node->next = NULL;

    if (list->head == NULL) {
        list->head = new_node;
        list->tail = new_node;
    } else {
        list->tail->next = new_node;
        list->tail = new_node;
    }

    ++list->size;

    return 0;
}

int list_push_front(singly_linked_list *list, student const *data) {
    if (list == NULL) {
        return 1;
    }

    if (data == NULL) {
        return 2;
    }

    allocator_block block = NULL;

    if (allocator_malloc(
            list->context,
            sizeof(list_node),
            &block) != 0) {
        return 3;
    }

    list_node *new_node = block;

    new_node->data = *data;
    new_node->next = list->head;

    if (list->head == NULL) {
        list->tail = new_node;
    }

    list->head = new_node;
    ++list->size;

    return 0;
}

int list_pop_front(singly_linked_list *list) {
    if (list == NULL) {
        return 1;
    }

    if (list->head == NULL) {
        return 2;
    }

    allocator_block block = list->head;

    list->head = list->head->next;

    if (list->head == NULL) {
        list->tail = NULL;
    }

    --list->size;

    return allocator_free(list->context, &block);
}

int list_deinit(singly_linked_list *list) {
    if (list == NULL) {
        return 1;
    }

    while (list->head != NULL) {
        int status = list_pop_front(list);

        if (status != 0) {
            return status;
        }
    }

    list->context = NULL;

    return 0;
}

int list_print(singly_linked_list const *list) {
    if (list == NULL) {
        return 1;
    }

    list_node const *current = list->head;

    while (current != NULL) {
        printf(
            "%zu %s %s %s\n",
            current->data.id,
            current->data.name,
            current->data.surname,
            current->data.birthday
        );
        current = current->next;
    }

    return 0;
}

int validate_string(const char *str, size_t max_length) {
    if (str == NULL) {
        return 0;
    }

    size_t length = strlen(str);

    if (length == 0 || length > max_length) {
        return 0;
    }

    for (size_t i = 0; i < length; ++i) {
        if (!((str[i] >= 'a' && str[i] <= 'z') ||
              (str[i] >= 'A' && str[i] <= 'Z'))) {
            return 0;
        }
    }

    return 1;
}

int validate_id(const char *str, size_t *result) {
    if (str == NULL || result == NULL || *str == '\0') {
        return 0;
    }
    for (size_t i = 0; str[i] != '\0'; ++i) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
    }
    errno = 0;
    uintmax_t value = strtoumax(str, NULL, 10);
    if (errno == ERANGE || value == 0 || value > SIZE_MAX) {
        return 0;
    }
    *result = (size_t)value;

    return 1;
}

int is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) ||
           year % 400 == 0;
}

long date_to_days(int day, int month, int year) {
    static const int days_in_month[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (year < 1 || month < 1 || month > 12) {
        return -1;
    }

    int max_day = days_in_month[month - 1];

    if (month == 2 && is_leap_year(year)) {
        ++max_day;
    }

    if (day < 1 || day > max_day) {
        return -1;
    }

    long previous_years = year - 1;
    long days = previous_years * 365L + previous_years / 4 - previous_years / 100 + previous_years / 400;

    for (int i = 0; i < month - 1; ++i) {
        days += days_in_month[i];
    }

    if (month > 2 && is_leap_year(year)) {
        ++days;
    }

    return days + day;
}

long get_current_days(void) {
    time_t now = time(NULL);

    if (now == (time_t)-1) {
        return -1;
    }

    struct tm *current = localtime(&now);

    if (current == NULL) {
        return -1;
    }

    return date_to_days(
        current->tm_mday,
        current->tm_mon + 1,
        current->tm_year + 1900
    );
}

long parse_birthday(const char *birthday) {
    if (birthday == NULL || strlen(birthday) != 10) {
        return -1;
    }

    for (size_t i = 0; i < 10; ++i) {
        if (i == 2 || i == 5) {
            if (birthday[i] != '.') {
                return -1;
            }
        } else {
            if (birthday[i] < '0' || birthday[i] > '9') {
                return -1;
            }
        }
    }

    int day = atoi(birthday);
    int month = atoi(birthday + 3);
    int year = atoi(birthday + 6);

    return date_to_days(day, month, year);
}

int validate_birthday(const char *birthday, long current_days) {
    long birth_days = parse_birthday(birthday);
    return birth_days != -1 && birth_days <= current_days;
}

int read_students(const char *filename, singly_linked_list *list) {
    if (filename == NULL || list == NULL) {
        return 1;
    }

    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        return 2;
    }

    long current_days = get_current_days();

    if (current_days == -1) {
        fclose(file);
        return 3;
    }

    char line[256];
    size_t line_number = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        ++line_number;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            fprintf(stderr, "Line %zu is too long\n", line_number);
            fclose(file);
            return 4;
        }

        char *id = strtok(line, " \t\r\n");
        char *name = strtok(NULL, " \t\r\n");
        char *surname = strtok(NULL, " \t\r\n");
        char *birthday = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");

        if (id == NULL) {
            continue;
        }

        student data;

        if (name == NULL || surname == NULL ||
            birthday == NULL || extra != NULL ||
            !validate_id(id, &data.id) ||
            !validate_string(name, 10) ||
            !validate_string(surname, 15) ||
            !validate_birthday(birthday, current_days)) {

            fprintf(stderr, "Invalid data in line %zu\n", line_number);

            fclose(file);
            return 4;
        }

        strcpy(data.name, name);
        strcpy(data.surname, surname);
        strcpy(data.birthday, birthday);

        if (list_push_back(list, &data) != 0) {
            fclose(file);
            return 5;
        }
    }

    if (ferror(file)) {
        fclose(file);
        return 6;
    }

    fclose(file);

    return 0;
}

int student_compare(const student *first, const student *second, long current_days) {
    long first_age =
        current_days - parse_birthday(first->birthday);

    long second_age =
        current_days - parse_birthday(second->birthday);

    if (first_age > second_age) {
        return -1;
    }

    if (first_age < second_age) {
        return 1;
    }

    return 0;
}

static list_node *split_list(list_node *head) {
    list_node *slow = head;
    list_node *fast = head->next;

    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
    }

    list_node *second = slow->next;

    slow->next = NULL;

    return second;
}

static list_node *merge_lists(list_node *left, list_node *right, long current_days) {
    list_node dummy = {0};
    list_node *tail = &dummy;

    while (left != NULL && right != NULL) {
        if (student_compare(
                &left->data,
                &right->data,
                current_days) <= 0) {

            tail->next = left;
            left = left->next;
        } else {
            tail->next = right;
            right = right->next;
        }

        tail = tail->next;
    }

    if (left != NULL) {
        tail->next = left;
    } else {
        tail->next = right;
    }

    return dummy.next;
}

static list_node *merge_sort(list_node *head, long current_days) {
    if (head == NULL || head->next == NULL) {
        return head;
    }

    list_node *second = split_list(head);

    list_node *left = merge_sort(head, current_days);
    list_node *right = merge_sort(second, current_days);

    return merge_lists(left, right, current_days);
}

int list_sort(singly_linked_list *list) {
    if (list == NULL) {
        return 1;
    }

    if (list->size < 2) {
        return 0;
    }

    long current_days = get_current_days();

    if (current_days == -1) {
        return 2;
    }

    list->head = merge_sort(list->head, current_days);

    list->tail = list->head;

    while (list->tail->next != NULL) {
        list->tail = list->tail->next;
    }

    return 0;
}

int write_students(const char *filename, const singly_linked_list *list) {
    if (filename == NULL || list == NULL) {
        return 1;
    }

    FILE *file = fopen(filename, "w");

    if (file == NULL) {
        return 2;
    }

    const list_node *current = list->head;

    while (current != NULL) {
        if (fprintf(
                file,
                "%zu %s %s %s\n",
                current->data.id,
                current->data.name,
                current->data.surname,
                current->data.birthday) < 0) {

            fclose(file);
            return 3;
        }

        current = current->next;
    }

    if (fclose(file) != 0) {
        return 3;
    }

    return 0;
}


// Проверка аллокатора
// int main(void) {
//     allocator_context context = NULL;
//     int status;

//     srand((unsigned)time(NULL));

//     status = allocator_init(
//         NULL,
//         &context,
//         allocator_sorted_list_allocate,
//         allocator_sorted_list_deallocate,
//         5267,
//         ALLOCATOR_FIT_MODE_FIRST
//     );

//     if (status != 0) {
//         printf("Allocator initialization error: %d\n", status);
//         return 1;
//     }

//     printf("ALLOCATOR INITIAL STATE:\n");
//     print_allocator(context);

//     printf("\nFIRST FIT TEST:\n");
//     random_test(context);

//     printf("\nBEST FIT TEST:\n");
//     allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_BEST);
//     random_test(context);

//     printf("\nWORST FIT TEST:\n");
//     allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_WORST);
//     random_test(context);

//     printf("\nALLOCATOR FINAL STATE:\n");
//     print_allocator(context);

//     status = allocator_deinit(&context);

//     if (status != 0) {
//         printf("Allocator deinitialization error: %d\n", status);
//         return 1;
//     }

//     return 0;
// }

int main(int argc, char *argv[]) {

    if (argc < 3) {
        return -1;
    }

    // Основная иницилизация
    allocator_context context = NULL;
    singly_linked_list list;

    int status = allocator_init(
        NULL,
        &context,
        allocator_sorted_list_allocate,
        allocator_sorted_list_deallocate,
        10000,
        ALLOCATOR_FIT_MODE_FIRST
    );

    if (status != 0) {
        return 1;
    }

    status = list_init(&list, context);
    if (status != 0) {
        allocator_deinit(&context);
        return 3;
    }

    // Иницилизируем наш связный список
    status = read_students(argv[1], &list);
    if (status != 0) {
        fprintf(stderr, "Reading error: %d\n", status);
        list_deinit(&list);
        allocator_deinit(&context);
        return status;
    }


    printf("Students:\n");
    list_print(&list);

    status = list_sort(&list);
    if (status != 0) {
        fprintf(stderr, "Sorting error: %d\n", status);
        list_deinit(&list);
        allocator_deinit(&context);
        return status;
    }

    printf("Students:\n");
    list_print(&list);

    status = write_students(argv[2], &list);
    if (status != 0) {
        fprintf(stderr, "Writing error: %d\n", status);
    }
    
    list_deinit(&list);
    allocator_deinit(&context);

    return status;
}

// Инструкция 

// Работа с аллокатором:

// Иницилизация:
// allocator_context context = NULL;
//     singly_linked_list list;

//     int status = allocator_init(
//         NULL,
//         &context,
//         allocator_sorted_list_allocate,
//         allocator_sorted_list_deallocate,
//         10000,
//         ALLOCATOR_FIT_MODE_FIRST
//     );


// Выделение памяти / освобождение памяти
// allocator_block block = NULL;

// allocator_malloc(context, 100, &block); / allocator_free(context, &block);

// Изменение режима:
// allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_FIRST);
// allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_BEST);
// allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_WORST);

// Просмотр состояния:
// allocator_dump(context, print_block);

// Уничтожение аллокатора:
// allocator_deinit(&context);

// Однонаправленный список:

// Иницилизация

// singly_linked_list list;
// list_init(&list, context);

// Студент:

// student data = { id, "name", "surname", "bi.rt.hday"};

// Работа с самим списком:
//list_push_back(&list, &data); list_push_front(&list, &data); list_pop_front(&list); size_t size = list.size;
// list_deinit(&list); (уничтожение списка) list_print(&list); (вывод списка)

// Валидация:

// size_t id;
// validate_id("123", &id);
// validate_string("Boris", 10);
// validate_string("Ivanov", 15);
// is_leap_year(2024);
// validate_birthday("12.03.2007", get_current_days());

// long age = get_current_days() - parse_birthday("12.03.2007"); (возраст в днях)

// Файлы и сортировка:

// read_students("input.txt", &list);
// list_sort(&list);
// write_students("output.txt", &list);