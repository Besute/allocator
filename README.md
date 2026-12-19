# Сортировка студентов по возрасту

Лабораторная работа на C, вариант **2 (1-1-2)**. Программа читает записи из файла, проверяет их и сортирует студентов от старших к младшим по возрасту в днях. Узлы однонаправленного списка размещаются в памяти собственного аллокатора со списком свободных блоков, упорядоченным по адресам.

Первый аргумент задаёт путь к исходным данным, второй - путь для записи результата. Существующий выходной файл перезаписывается. Для путей с пробелами используйте кавычки.

## Usage
Нижеперечисленный код несёт в себе смысл ознакомить с интерфейсами для взаимодействия с программой 

### Работа с аллокатором:

```c
// Иницилизация:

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


// Выделение памяти / освобождение памяти
allocator_block block = NULL;

allocator_malloc(context, 100, &block); / allocator_free(context, &block);

// Изменение режима:
allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_FIRST);
allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_BEST);
allocator_set_fit_mode(context, ALLOCATOR_FIT_MODE_WORST);

// Просмотр состояния:
allocator_dump(context, print_block);

// Уничтожение аллокатора:
allocator_deinit(&context);
```

### Однонаправленный список:

```c
// Иницилизация

singly_linked_list list;
list_init(&list, context);

// Студент:

student data = { id, "name", "surname", "bi.rt.hday"};

// Работа с самим списком:

list_push_back(&list, &data); list_push_front(&list, &data); list_pop_front(&list); size_t size = list.size;
list_deinit(&list); (уничтожение списка) list_print(&list); (вывод списка)
```
```c
// Валидация:

size_t id;

validate_id("123", &id);
validate_string("Boris", 10);
validate_string("Ivanov", 15);
is_leap_year(2024);
validate_birthday("12.03.2007", get_current_days());

long age = get_current_days() - parse_birthday("12.03.2007"); (возраст в днях)
```
```c
// Файлы и сортировка:

read_students("input.txt", &list);
list_sort(&list);
write_students("output.txt", &list);
```