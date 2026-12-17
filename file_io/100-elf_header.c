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
	return (((val & 0x00000000000000ffULL) << 56) |
		((val & 0x000000000000ff00ULL) << 40) |
		((val & 0x0000000000ff0000ULL) << 24) |
		((val & 0x00000000ff000000ULL) << 8) |
		((val & 0x000000ff00000000ULL) >> 8) |
		((val & 0x0000ff0000000000ULL) >> 24) |
		((val & 0x00ff000000000000ULL) >> 40) |
		((val & 0xff00000000000000ULL) >> 56));
}

/**
 * print_magic - prints the ELF magic bytes
 * @e_ident: ELF identification array
 */
static void print_magic(const unsigned char *e_ident)
{
	int i;

	printf("  Magic:  ");
	for (i = 0; i < EI_NIDENT; i++)
		printf(" %02x", e_ident[i]);
	printf("\n");
}

/**
 * print_class - prints the ELF class
 * @cls: class byte from e_ident[EI_CLASS]
 */
static void print_class(unsigned char cls)
{
	printf("  Class:                             ");
	if (cls == ELFCLASSNONE)
		printf("none\n");
	else if (cls == ELFCLASS32)
		printf("ELF32\n");
	else if (cls == ELFCLASS64)
		printf("ELF64\n");
	else
		printf("<unknown: %x>\n", cls);
}

/**
 * print_data - prints the ELF data encoding
 * @data: data byte from e_ident[EI_DATA]
 */
static void print_data(unsigned char data)
{
	printf("  Data:                              ");
	if (data == ELFDATANONE)
		printf("none\n");
	else if (data == ELFDATA2LSB)
		printf("2's complement, little endian\n");
	else if (data == ELFDATA2MSB)
		printf("2's complement, big endian\n");
	else
		printf("<unknown: %x>\n", data);
}

/**
 * print_version - prints the ELF version
 * @ver: version byte from e_ident[EI_VERSION]
 */
static void print_version(unsigned char ver)
{
	printf("  Version:                           ");
	if (ver == EV_CURRENT)
		printf("1 (current)\n");
	else
		printf("%d\n", ver);
}

/**
 * print_osabi - prints the ELF OS/ABI field
 * @osabi: OS/ABI byte from e_ident[EI_OSABI]
 */
static void print_osabi(unsigned char osabi)
{
	printf("  OS/ABI:                            ");
	switch (osabi)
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
		printf("<unknown: %x>\n", osabi);
		break;
	}
}

/**
 * print_type - prints the ELF object file type
 * @e_type: object type value
 * @data: endianness indicator
 */
static void print_type(uint16_t e_type, unsigned char data)
{
	int is_be = (data == ELFDATA2MSB);
	int is_host_be = (htonl(1) == 1);
	uint16_t val = (is_be != is_host_be) ? swap16(e_type) : e_type;

	printf("  Type:                              ");
	switch (val)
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
		printf("<unknown: %x>\n", val);
		break;
	}
}

/**
 * print_entry - prints the entry point address in hex
 * @entry: 64-bit representation of entry point address
 * @is_32: non-zero if ELF32
 * @data: endianness indicator
 */
static void print_entry(uint64_t entry, int is_32, unsigned char data)
{
	int is_be = (data == ELFDATA2MSB);
	int is_host_be = (htonl(1) == 1);

	printf("  Entry point address:               ");
	if (is_32)
	{
		uint32_t v32 = (uint32_t)entry;

		if (is_be != is_host_be)
			v32 = swap32(v32);
		printf("0x%x\n", (unsigned int)v32);
	}
	else
	{
		uint64_t v64 = entry;

		if (is_be != is_host_be)
			v64 = swap64(v64);
		printf("0x%lx\n", (unsigned long)v64);
	}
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
	ssize_t r;
	Elf64_Ehdr eh64;
	Elf32_Ehdr eh32;

	if (ac != 2)
		err_exit("Usage: elf_header elf_filename", -1);

	fd = open(av[1], O_RDONLY);
	if (fd < 0)
		err_exit("Cannot open file", -1);

	r = read(fd, &eh64, sizeof(eh64));
	if (r != (ssize_t)sizeof(eh64))
		err_exit("Cannot read ELF header", fd);

	if (eh64.e_ident[EI_MAG0] != ELFMAG0 ||
		eh64.e_ident[EI_MAG1] != ELFMAG1 ||
		eh64.e_ident[EI_MAG2] != ELFMAG2 ||
		eh64.e_ident[EI_MAG3] != ELFMAG3)
		err_exit("Not a valid ELF file", fd);

	printf("ELF Header:\n");
	print_magic(eh64.e_ident);
	print_class(eh64.e_ident[EI_CLASS]);
	print_data(eh64.e_ident[EI_DATA]);
	print_version(eh64.e_ident[EI_VERSION]);
	print_osabi(eh64.e_ident[EI_OSABI]);
	printf("  ABI Version:                       %d\n",
		eh64.e_ident[EI_ABIVERSION]);

	if (eh64.e_ident[EI_CLASS] == ELFCLASS32)
	{
		if (lseek(fd, 0, SEEK_SET) == (off_t)-1)
			err_exit("Cannot seek in file", fd);
		r = read(fd, &eh32, sizeof(eh32));
		if (r != (ssize_t)sizeof(eh32))
			err_exit("Cannot read ELF32 header", fd);
		print_type(eh32.e_type, eh64.e_ident[EI_DATA]);
		print_entry((uint64_t)eh32.e_entry, 1, eh64.e_ident[EI_DATA]);
	}
	else
	{
		print_type(eh64.e_type, eh64.e_ident[EI_DATA]);
		print_entry(eh64.e_entry, 0, eh64.e_ident[EI_DATA]);
	}

	if (close(fd) != 0)
		err_exit("Cannot close file descriptor", -1);

	return (0);
}
