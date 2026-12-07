#ifndef SMM_DATABASE_H
#define SMM_DATABASE_H
int smmdb_addTail(int list_nr, void *obj);
int smmdb_len(int list_nr);
void *smmdb_getData(int list_nr, int index);
void smmdb_clear(int list_nr, void (*free_object)(void *));
#endif
