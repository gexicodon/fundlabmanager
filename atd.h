#ifndef ATD_LIST

#define ATD_LIST
#include "manager.h"

typedef struct listNode {
    unsigned int id;
    char name[11];
    char surname[16];
    char birthday[11];
    int day;
    int month;
    int year;
    struct listNode *next;
} listNode;

typedef struct 
{
    listNode *head;
    allocator_context allocator;
} linkedList;

void list_init(linkedList *list, allocator_context allocator);
int is_valid_latin_string(const char *str, size_t max_len);
int validate_and_parse_date(const char *birthday, int *day, int *month, int *year);
listNode *list_create_node(linkedList *list, unsigned int id, const char *name, const char *surname, const char *birthday);
int list_push_back(linkedList *list, unsigned int id, const char *name, const char *surname, const char *birthday);
void list_sort_by_age(linkedList *list);
long list_get_age_in_days(const listNode *node);
void list_deinit(linkedList *list); 
void list_print(linkedList *list);
int list_remove_by_id(linkedList *list, unsigned int id);

#endif
