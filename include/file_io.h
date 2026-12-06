#ifndef FILE_IO_H
#define FILE_IO_H

#include <stddef.h>

int ensure_directory(const char *path, unsigned int mode);
int read_file_exact(const char *path, unsigned char *buffer, size_t expected_size);
int write_file(const char *path, const unsigned char *buffer, size_t size, int private_file);

#endif
