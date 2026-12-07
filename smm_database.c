#include "smm_common.h"
#include "smm_database.h"
typedef struct node { void *obj; struct node *next; } node_t;
static node_t *heads[MAX_LIST], *tails[MAX_LIST];
static int counts[MAX_LIST];
int smmdb_addTail(int list_nr, void *obj) {
    if (list_nr < 0 || list_nr >= MAX_LIST || obj == NULL) return -1;
    node_t *n = malloc(sizeof(*n));
    if (!n) return -1;
    n->obj = obj; n->next = NULL;
    if (tails[list_nr]) tails[list_nr]->next = n; else heads[list_nr] = n;
    tails[list_nr] = n; counts[list_nr]++;
    return 0;
}
int smmdb_len(int list_nr) {
    if (list_nr < 0 || list_nr >= MAX_LIST) return 0;
    return counts[list_nr];
}
void *smmdb_getData(int list_nr, int index) {
    if (list_nr < 0 || list_nr >= MAX_LIST || index < 0 || index >= counts[list_nr]) return NULL;
    node_t *p = heads[list_nr];
    while (index-- && p) p = p->next;
    return p ? p->obj : NULL;
}
void smmdb_clear(int list_nr, void (*free_object)(void *)) {
    if (list_nr < 0 || list_nr >= MAX_LIST) return;
    node_t *p = heads[list_nr];
    while (p) { node_t *next = p->next; if (free_object) free_object(p->obj); free(p); p = next; }
    heads[list_nr] = tails[list_nr] = NULL; counts[list_nr] = 0;
}
