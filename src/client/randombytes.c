#define _GNU_SOURCE
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/random.h>

/* mlkem-native delegates randomized APIs to the application RNG. */
int randombytes(uint8_t *out, size_t outlen)
{
    size_t offset = 0;
    while (offset < outlen) {
        ssize_t count = getrandom(out + offset, outlen - offset, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return -1;
        offset += (size_t)count;
    }
    return 0;
}
