#include "main.h"

/**
 * _strlen - computes the length of a string
 * @s: input string
 *
 * Return: length of s
 */
static int _strlen(char *s)
{
	int len = 0;

	if (s == NULL)
		return (0);

	while (s[len] != '\0')
		len++;

	return (len);
}

/**
 * create_file - creates a file and writes text_content to it
 * @filename: name of the file to create
 * @text_content: NULL-terminated string to write to the file
 *
 * Return: 1 on success, -1 on failure
 */
int create_file(const char *filename, char *text_content)
{
	int fd;
	int len;
	ssize_t w_bytes;

	if (filename == NULL)
		return (-1);

	fd = open(filename, O_CREAT | O_RDWR | O_TRUNC, 0600);
	if (fd == -1)
		return (-1);

	if (text_content != NULL)
	{
		len = _strlen(text_content);
		w_bytes = write(fd, text_content, len);
		if (w_bytes == -1 || w_bytes != len)
		{
			close(fd);
			return (-1);
		}
	}

	close(fd);
	return (1);
}
