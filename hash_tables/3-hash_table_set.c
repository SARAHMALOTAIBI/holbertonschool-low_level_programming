#include "hash_tables.h"

/**
 * create_node - creates a new hash node with duplicated key and value
 * @key: key string
 * @value_copy: duplicated value string
 *
 * Return: pointer to new node, or NULL on failure
 */
static hash_node_t *create_node(const char *key, char *value_copy)
{
	hash_node_t *node;
	char *key_copy;

	node = malloc(sizeof(hash_node_t));
	if (node == NULL)
		return (NULL);

	key_copy = strdup(key);
	if (key_copy == NULL)
	{
		free(node);
		return (NULL);
	}

	node->key = key_copy;
	node->value = value_copy;
	node->next = NULL;
	return (node);
}

/**
 * hash_table_set - adds or updates an element in the hash table
 * @ht: pointer to the hash table
 * @key: key string (cannot be empty)
 * @value: value string (must be duplicated, can be empty)
 *
 * Return: 1 on success, 0 on failure
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	unsigned long int index;
	hash_node_t *current, *new_node;
	char *value_copy;

	if (ht == NULL || ht->array == NULL || ht->size == 0 ||
	    key == NULL || *key == '\0' || value == NULL)
		return (0);

	value_copy = strdup(value);
	if (value_copy == NULL)
		return (0);

	index = key_index((const unsigned char *)key, ht->size);
	current = ht->array[index];
	while (current != NULL)
	{
		if (strcmp(current->key, key) == 0)
		{
			free(current->value);
			current->value = value_copy;
			return (1);
		}
		current = current->next;
	}

	new_node = create_node(key, value_copy);
	if (new_node == NULL)
	{
		free(value_copy);
		return (0);
	}

	new_node->next = ht->array[index];
	ht->array[index] = new_node;
	return (1);
}
