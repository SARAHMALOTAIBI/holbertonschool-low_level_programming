#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define BUF_SIZE 1024

/**
 * close_fd - closes a file descriptor and exits with code 100 on failure
 * @fd: file descriptor to close
 */
static void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * open_files - opens source and destination files for copying
 * @file_from: source file path
 * @file_to: destination file path
 * @fd_from: pointer to store source file descriptor
 * @fd_to: pointer to store destination file descriptor
 */
static void open_files(const char *file_from, const char *file_to,
		int *fd_from, int *fd_to)
{
	*fd_from = open(file_from, O_RDONLY);
	if (*fd_from == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", file_from);
		exit(98);
	}

	*fd_to = open(file_to, O_CREAT | O_WRONLY | O_TRUNC, 0664);
	if (*fd_to == -1)
	{
		close_fd(*fd_from);
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", file_to);
		exit(99);
	}
}

/**
 * copy_stream - reads from source fd in chunks and writes to destination fd
 * @fd_from: source file descriptor
 * @fd_to: destination file descriptor
 * @file_from: source file path for error reporting
 * @file_to: destination file path for error reporting
 */
static void copy_stream(int fd_from, int fd_to,
		const char *file_from, const char *file_to)
{
	char buf[BUF_SIZE];
	ssize_t r_bytes, w_bytes;

	while (1)
	{
		r_bytes = read(fd_from, buf, BUF_SIZE);
		if (r_bytes == -1)
		{
			close_fd(fd_from);
			close_fd(fd_to);
			dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", file_from);
			exit(98);
		}
		if (r_bytes == 0)
			break;

		w_bytes = write(fd_to, buf, r_bytes);
		if (w_bytes == -1 || w_bytes != r_bytes)
		{
			close_fd(fd_from);
			close_fd(fd_to);
			dprintf(STDERR_FILENO, "Error: Can't write to %s\n", file_to);
			exit(99);
		}
	}
}

/**
 * main - copies the content of a file to another file
 * @ac: argument count
 * @av: argument vector
 *
 * Return: 0 on success
 */
int main(int ac, char **av)
{
	int fd_from, fd_to;

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}

	open_files(av[1], av[2], &fd_from, &fd_to);
	copy_stream(fd_from, fd_to, av[1], av[2]);
	close_fd(fd_from);
	close_fd(fd_to);

	return (0);
}
