#include "main.h"
#include <stddef.h>

/**
 * _str_len - computes the length of a string recursively
 * @s: input string
 *
 * Return: length of s
 */
int _str_len(char *s)
{
	if (*s == '\0')
		return (0);

	return (1 + _str_len(s + 1));
}

/**
 * _check_pal - checks recursively if a string is a palindrome
 * @s: input string
 * @start: left index
 * @end: right index
 *
 * Return: 1 if palindrome, 0 otherwise
 */
int _check_pal(char *s, int start, int end)
{
	if (start >= end)
		return (1);

	if (s[start] != s[end])
		return (0);

	return (_check_pal(s, start + 1, end - 1));
}

/**
 * is_palindrome - returns 1 if a string is a palindrome and 0 if not
 * @s: input string
 *
 * Return: 1 if s is a palindrome, 0 otherwise
 */
int is_palindrome(char *s)
{
	if (s == NULL || *s == '\0')
		return (1);

	return (_check_pal(s, 0, _str_len(s) - 1));
}
