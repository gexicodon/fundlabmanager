#include "manager.h"
#include "atd.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h> 
#include <time.h>

void list_init(linkedList *list, allocator_context allocator) {
    if (!list) return;

    list->head = NULL;
    list->allocator = allocator;
}

int is_valid_latin_string(const char *str, size_t max_len) {
    if (!str || str[0] == '\0') return 0;
    size_t len = 0;

    while (str[len] != '\0') {
        if (!isalpha((unsigned char)str[len])) return 0;
        len++;
        if (len > max_len) return 0;
    }

    return 1;
}

int validate_and_parse_date(const char *birthday, int *day, int *month, int *year) {
    if (!birthday || strlen(birthday) != 10) return 0;
    if (birthday[2] != '.' || birthday[5] != '.') return 0;

    int d = 0, y = 0, m = 0;

    if (sscanf(birthday, "%2d.%2d.%4d", &d, &m, &y) != 3) {
        return 0;
    }

    if (y < 1 || m < 1 || m > 12 || d < 1) return 0;

    int days_in_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int is_leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (is_leap) days_in_month[2] = 29;

    if (d > days_in_month[m]) return 0;

    *day = d;
    *month = m;
    *year = y;
    return 1;

}

listNode *list_create_node(linkedList *list, unsigned int id, const char *name, const char *surname, const char *birthday) {
    if (!list || !list->allocator || id == 0) return NULL;
    if (!is_valid_latin_string(name, 10) || !is_valid_latin_string(surname, 15)) return NULL;

    int day = 0, month = 0, year = 0;
    if (!validate_and_parse_date(birthday, &day, &month, &year)) return NULL;

    allocator_block node_block = NULL;
    allocator_malloc(list->allocator, sizeof(listNode), &node_block);
    if (!node_block) return NULL;

    listNode *new_node = (listNode *)node_block;
    new_node->id = id;

    strcpy(new_node->name, name);
    strcpy(new_node->surname, surname);
    strcpy(new_node->birthday, birthday);

    new_node->day = day;
    new_node->month = month;
    new_node->year = year;
    new_node->next = NULL;

    return new_node;
}

int list_push_back(linkedList *list, unsigned int id, const char *name, const char *surname, const char *birthday) {
    if (!list) return 0;

    listNode *new_node = list_create_node(list, id, name, surname, birthday);
    if (!new_node) return 0;

    if (list->head == NULL) {
        list->head = new_node;
        return 1;
    }

    listNode *current = list->head;
    while (current->next != NULL)
    {
        current = current->next;
    }
    current->next = new_node;
    return 1;    
}

int list_remove_by_id(linkedList *list, unsigned int id) {
    if (!list || !list->head) return 0;

    listNode *current = list->head;
    listNode *prev = NULL;

    while (current != NULL && current->id != id) {
        prev = current;
        current = current->next;
    }

    if (current == NULL) return 0;

    if (prev == NULL) {
        list->head = current->next;
    } else {
        prev->next = current->next;
    }
    
    allocator_block block_to_free = current;
    allocator_free(list->allocator, &block_to_free);
    return 1;
}

long list_get_age_in_days(const listNode *node) {
    time_t now = time(NULL);
    struct tm today = *localtime(&now);
    today.tm_hour = 12; today.tm_min = 0; today.tm_sec = 0;

    struct tm birth = {0};
    birth.tm_mday = node->day;
    birth.tm_mon = node->month - 1;
    birth.tm_year = node->year - 1900;
    birth.tm_hour = 12;

    return (long)((mktime(&today) - mktime(&birth)) / 86400);
}


void list_sort_by_age(linkedList *list) {
    if (!list || !list->head || !list->head->next) return;

    int swapped;
    listNode dummy;
    dummy.next = list->head;

    do {
        swapped = 0;
        listNode *prev = &dummy;
        listNode *curr = dummy.next;

        while (curr != NULL && curr->next != NULL) {
            listNode *next = curr->next;

            if (list_get_age_in_days(curr) < list_get_age_in_days(next)) {
                curr->next = next->next;
                next->next = curr;
                prev->next = next;

                swapped = 1;
                prev = next;
            } else {
                prev = curr;
                curr = curr->next;
            }
        }
    } while (swapped);

    list->head = dummy.next;
}

void list_deinit(linkedList *list) {
    if (!list) return;

    listNode *current = list->head;
    while (current != NULL) {
        listNode *next = current->next;
        if (list->allocator) {
            allocator_block block_to_free = current;
            allocator_free(list->allocator, &block_to_free);
        }
        current = next;
    }


    list->head = NULL;
    list->allocator = NULL;
}

void list_print(linkedList *list) {
    if (!list) return;

    listNode *current = list->head;
    while (current != NULL)
    {
        printf("ID:%u Name:%s Surname:%s Birthday:%s \n", current->id, current->name, current->surname, current->birthday);
        current = current->next;
    }
    
}