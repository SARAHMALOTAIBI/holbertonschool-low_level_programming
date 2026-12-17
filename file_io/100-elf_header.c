#include <elf.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * err_exit - prints an error message to stderr and exits with code 98
 * @msg: error message to display
 * @fd: file descriptor to close if non-negative
 */
static void err_exit(const char *msg, int fd)
{
	if (fd >= 0)
		close(fd);
	dprintf(STDERR_FILENO, "Error: %s\n", msg);
	exit(98);
}

/**
 * host_is_big_endian - checks whether the host system is big-endian
 *
 * Return: 1 if big-endian, 0 if little-endian
 */
static int host_is_big_endian(void)
{
	uint32_t val = 1;
	unsigned char *bytes = (unsigned char *)&val;

	return (bytes[0] == 0);
}

/**
 * swap16 - swaps byte order of a 16-bit unsigned integer
 * @val: value to swap
 *
 * Return: byte-swapped 16-bit value
 */
static uint16_t swap16(uint16_t val)
{
	return ((uint16_t)((val >> 8) | (val << 8)));
}

/**
 * swap32 - swaps byte order of a 32-bit unsigned integer
 * @val: value to swap
 *
 * Return: byte-swapped 32-bit value
 */
static uint32_t swap32(uint32_t val)
{
	return (((val & 0x000000ffU) << 24) |
		((val & 0x0000ff00U) << 8) |
		((val & 0x00ff0000U) >> 8) |
		((val & 0xff000000U) >> 24));
}

/**
 * swap64 - swaps byte order of a 64-bit unsigned integer
 * @val: value to swap
 *
 * Return: byte-swapped 64-bit value
 */
static uint64_t swap64(uint64_t val)
{
	uint64_t res = 0;
	int i;

	for (i = 0; i < 8; i++)
	{
		res <<= 8;
		res |= ((val >> (i * 8)) & 0xffUL);
	}
	return (res);
}

/**
 * print_osabi - prints the OS/ABI and ABI version fields
 * @e_ident: ELF identification array
 */
static void print_osabi(const unsigned char *e_ident)
{
	printf("  OS/ABI:                            ");
	switch (e_ident[EI_OSABI])
	{
	case ELFOSABI_NONE:
		printf("UNIX - System V\n");
		break;
	case ELFOSABI_HPUX:
		printf("UNIX - HP-UX\n");
		break;
	case ELFOSABI_NETBSD:
		printf("UNIX - NetBSD\n");
		break;
	case ELFOSABI_LINUX:
		printf("UNIX - Linux\n");
		break;
	case ELFOSABI_SOLARIS:
		printf("UNIX - Solaris\n");
		break;
	case ELFOSABI_IRIX:
		printf("UNIX - IRIX\n");
		break;
	case ELFOSABI_FREEBSD:
		printf("UNIX - FreeBSD\n");
		break;
	case ELFOSABI_TRU64:
		printf("UNIX - TRU64\n");
		break;
	case ELFOSABI_ARM:
		printf("ARM\n");
		break;
	case ELFOSABI_STANDALONE:
		printf("Standalone App\n");
		break;
	default:
		printf("<unknown: %x>\n", e_ident[EI_OSABI]);
		break;
	}
	printf("  ABI Version:                       %d\n",
		e_ident[EI_ABIVERSION]);
}

/**
 * print_ident - prints magic, class, data, version, OS/ABI, and ABI version
 * @e_ident: ELF identification array
 */
static void print_ident(const unsigned char *e_ident)
{
	int i;

	printf("  Magic:  ");
	for (i = 0; i < EI_NIDENT; i++)
		printf(" %02x", e_ident[i]);
	printf("\n  Class:                             ");
	if (e_ident[EI_CLASS] == ELFCLASSNONE)
		printf("none\n");
	else if (e_ident[EI_CLASS] == ELFCLASS32)
		printf("ELF32\n");
	else if (e_ident[EI_CLASS] == ELFCLASS64)
		printf("ELF64\n");
	else
		printf("<unknown: %x>\n", e_ident[EI_CLASS]);
	printf("  Data:                              ");
	if (e_ident[EI_DATA] == ELFDATANONE)
		printf("none\n");
	else if (e_ident[EI_DATA] == ELFDATA2LSB)
		printf("2's complement, little endian\n");
	else if (e_ident[EI_DATA] == ELFDATA2MSB)
		printf("2's complement, big endian\n");
	else
		printf("<unknown: %x>\n", e_ident[EI_DATA]);
	printf("  Version:                           ");
	if (e_ident[EI_VERSION] == EV_CURRENT)
		printf("1 (current)\n");
	else
		printf("%d\n", e_ident[EI_VERSION]);
	print_osabi(e_ident);
}

/**
 * print_type_and_entry - prints ELF type and entry point address
 * @e_type: object type value
 * @entry: 64-bit representation of entry point address
 * @is_32: non-zero if ELF32
 * @data: endianness indicator
 */
static void print_type_and_entry(uint16_t e_type, uint64_t entry,
		int is_32, unsigned char data)
{
	int swap = ((data == ELFDATA2MSB) != host_is_big_endian());
	uint16_t t = swap ? swap16(e_type) : e_type;

	printf("  Type:                              ");
	switch (t)
	{
	case ET_NONE:
		printf("NONE (None)\n");
		break;
	case ET_REL:
		printf("REL (Relocatable file)\n");
		break;
	case ET_EXEC:
		printf("EXEC (Executable file)\n");
		break;
	case ET_DYN:
		printf("DYN (Shared object file)\n");
		break;
	case ET_CORE:
		printf("CORE (Core file)\n");
		break;
	default:
		printf("<unknown: %x>\n", t);
		break;
	}
	printf("  Entry point address:               ");
	if (is_32)
	{
		uint32_t v32 = swap ? swap32((uint32_t)entry) : (uint32_t)entry;

		printf("0x%x\n", (unsigned int)v32);
	}
	else
	{
		uint64_t v64 = swap ? swap64(entry) : entry;

		printf("0x%lx\n", (unsigned long)v64);
	}
}

/**
 * process_elf32 - seeks to start, reads ELF32 header, and prints type/entry
 * @fd: open file descriptor
 * @data: endianness indicator
 */
static void process_elf32(int fd, unsigned char data)
{
	Elf32_Ehdr eh32;
	ssize_t r;

	if (lseek(fd, 0, SEEK_SET) == (off_t)-1)
		err_exit("Cannot seek in file", fd);
	r = read(fd, &eh32, sizeof(eh32));
	if (r != (ssize_t)sizeof(eh32))
		err_exit("Cannot read ELF32 header", fd);
	print_type_and_entry(eh32.e_type, (uint64_t)eh32.e_entry, 1, data);
}

/**
 * main - displays information contained in the ELF header of an ELF file
 * @ac: argument count
 * @av: argument vector
 *
 * Return: 0 on success, or exits with 98 on failure
 */
int main(int ac, char **av)
{
	int fd;
	Elf64_Ehdr eh64;

	if (ac != 2)
		err_exit("Usage: elf_header elf_filename", -1);
	fd = open(av[1], O_RDONLY);
	if (fd < 0)
		err_exit("Cannot open file", -1);
	if (read(fd, &eh64, sizeof(eh64)) != (ssize_t)sizeof(eh64))
		err_exit("Cannot read ELF header", fd);
	if (eh64.e_ident[EI_MAG0] != ELFMAG0 || eh64.e_ident[EI_MAG1] != ELFMAG1 ||
		eh64.e_ident[EI_MAG2] != ELFMAG2 || eh64.e_ident[EI_MAG3] != ELFMAG3)
		err_exit("Not a valid ELF file", fd);
	printf("ELF Header:\n");
	print_ident(eh64.e_ident);
	if (eh64.e_ident[EI_CLASS] == ELFCLASS32)
		process_elf32(fd, eh64.e_ident[EI_DATA]);
	else
		print_type_and_entry(eh64.e_type, eh64.e_entry, 0,
			eh64.e_ident[EI_DATA]);
	if (close(fd) != 0)
		err_exit("Cannot close file descriptor", -1);
	return (0);
}
