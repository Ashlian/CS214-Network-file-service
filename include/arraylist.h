#ifndef ARRAYLIST_H
#define ARRAYLIST_H
typedef struct {
    char **data;
    unsigned capacity;
    unsigned length;
} Arraylist;

int al_init(Arraylist *list, unsigned cap);
int al_destroy(Arraylist *list);
unsigned al_length(Arraylist *list);
int al_append(Arraylist *list, char *item);
char *al_pop(Arraylist *list);

#endif