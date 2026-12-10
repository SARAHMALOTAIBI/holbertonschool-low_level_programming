#include <stdlib.h>
#include <string.h>
#include "store.h"

static node_t *find_node_by_id(store_t *st, const char *id)
{
        node_t *cur;

        if (!st || !id)
                return NULL;

        cur = st->head;
        while (cur) {
                if (cur->sess && cur->sess->id &&
                    strcmp(cur->sess->id, id) == 0)
                        return cur;
                cur = cur->next;
        }
        return NULL;
}

void store_init(store_t *st)
{
        if (!st)
                return;

        st->head = NULL;
}

int store_add(store_t *st, session_t *s)
{
        node_t *node;

        if (!s)
                return 0;

        if (!st || !s->id) {
                session_destroy(s);
                return 0;
        }

        if (find_node_by_id(st, s->id) != NULL) {
                session_destroy(s);
                return 0;
        }

        node = (node_t *)malloc(sizeof(*node));
        if (!node) {
                session_destroy(s);
                return 0;
        }

        node->sess = s;
        node->next = st->head;
        st->head = node;
        return 1;
}

session_t *store_get(store_t *st, const char *id)
{
        node_t *found;

        found = find_node_by_id(st, id);
        if (!found)
                return NULL;

        return found->sess;
}

int store_delete(store_t *st, const char *id, session_t **out)
{
        node_t *prev;
        node_t *cur;
        session_t *removed;

        if (!st || !id)
                return 0;

        prev = NULL;
        cur = st->head;
        while (cur) {
                if (cur->sess && cur->sess->id &&
                    strcmp(cur->sess->id, id) == 0) {
                        if (prev)
                                prev->next = cur->next;
                        else
                                st->head = cur->next;

                        removed = cur->sess;
                        cur->sess = NULL;
                        cur->next = NULL;
                        free(cur);

                        if (out)
                                *out = removed;
                        else
                                session_destroy(removed);

                        return 1;
                }
                prev = cur;
                cur = cur->next;
        }
        return 0;
}

void store_destroy(store_t *st)
{
        node_t *cur;
        node_t *next;

        if (!st)
                return;

        cur = st->head;
        st->head = NULL;

        while (cur) {
                next = cur->next;
                session_destroy(cur->sess);
                cur->sess = NULL;
                cur->next = NULL;
                free(cur);
                cur = next;
        }
}
