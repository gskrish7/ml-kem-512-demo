#define _POSIX_C_SOURCE 200809L
#include "file_io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int ensure_directory(const char *path, unsigned int mode)
{
    if (mkdir(path, (mode_t)mode) == 0 || errno == EEXIST) return 1;
    perror(path);
    return 0;
}

int read_file_exact(const char *path, unsigned char *buffer, size_t expected_size)
{
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { perror(path); return 0; }
    struct stat info;
    if (fstat(fd, &info) != 0) { perror(path); close(fd); return 0; }
    if (info.st_size < 0 || (uintmax_t)info.st_size != expected_size) {
        fprintf(stderr, "%s: invalid size (expected %zu bytes)\n", path, expected_size);
        close(fd);
        return 0;
    }
    size_t offset = 0;
    while (offset < expected_size) {
        ssize_t count = read(fd, buffer + offset, expected_size - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            if (count == 0) errno = EIO;
            perror(path); close(fd); return 0;
        }
        offset += (size_t)count;
    }
    if (close(fd) != 0) { perror(path); return 0; }
    return 1;
}

int write_file(const char *path, const unsigned char *buffer, size_t size, int private_file)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, private_file ? 0600 : 0666);
    if (fd < 0) { perror(path); return 0; }
    if (private_file && fchmod(fd, 0600) != 0) { perror("fchmod"); close(fd); return 0; }
    size_t offset = 0;
    while (offset < size) {
        ssize_t count = write(fd, buffer + offset, size - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            if (count == 0) errno = EIO;
            perror(path); close(fd); return 0;
        }
        offset += (size_t)count;
    }
    if (close(fd) != 0) { perror(path); return 0; }
    return 1;
}
