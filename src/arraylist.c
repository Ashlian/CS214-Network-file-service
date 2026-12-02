#include "arraylist.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int al_init(Arraylist *list, unsigned cap) {
    assert(cap > 0);
    list->data = malloc(cap * sizeof(void *));
    if (!list->data)
        return -1;
    list->capacity = cap;
    list->length = 0;
    return 0;
}

int al_destroy(Arraylist *list) {
    if (list->length > 0)
        return -1;
    free(list->data);
    return 0;
}

unsigned al_length(Arraylist *list) { return list->length; }

int al_append(Arraylist *list, char *item) {
    if (list->length == list->capacity) {
        unsigned newlen = list->capacity * 2;
        char **newdata = realloc(list->data, newlen * sizeof(char *));
        if (!newdata)
            return -1;
        list->capacity = newlen;
        list->data = newdata;
    }
    list->data[list->length] = item;
    list->length++;
    return 0;
}

char *al_pop(Arraylist *list) {
    if (list->length == 0)
        return NULL;
    list->length--;
    return list->data[list->length];
}