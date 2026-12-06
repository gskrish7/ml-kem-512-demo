#define _POSIX_C_SOURCE 200809L
#include "file_io.h"
#include "timing.h"
#include <mlkem_native.h>

#include <stdio.h>
#include <string.h>

#define PK_BYTES MLKEM512_PUBLICKEYBYTES
#define SK_BYTES MLKEM512_SECRETKEYBYTES
#define CT_BYTES MLKEM512_CIPHERTEXTBYTES
#define SS_BYTES MLKEM512_BYTES

static void wipe(void *ptr, size_t size)
{
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (size-- != 0) *p++ = 0;
}

static int keygen(void)
{
    unsigned char pk[PK_BYTES], sk[SK_BYTES];
    if (!ensure_directory("keys", 0700)) return 1;
    uint64_t start = monotonic_time_ns();
    int rc = mlkem_keypair(pk, sk);
    uint64_t end = monotonic_time_ns();
    if (rc != 0) {
        fprintf(stderr, "ML-KEM-512 key generation failed (code %d)\n", rc);
        wipe(sk, sizeof(sk)); return 1;
    }
    if (!write_file("keys/public_key.bin", pk, sizeof(pk), 0) ||
        !write_file("keys/private_key.bin", sk, sizeof(sk), 1)) {
        wipe(sk, sizeof(sk)); return 1;
    }
    puts("Key generation: SUCCESS");
    printf("Public key: %zu bytes; private key: %zu bytes\n", sizeof(pk), sizeof(sk));
    print_elapsed_us("Key generation", start, end);
    wipe(sk, sizeof(sk));
    return 0;
}

static int decapsulate(void)
{
    unsigned char sk[SK_BYTES], ct[CT_BYTES], ss[SS_BYTES];
    if (!read_file_exact("keys/private_key.bin", sk, sizeof(sk))) return 1;
    if (!read_file_exact("exchange/ciphertext.bin", ct, sizeof(ct))) { wipe(sk, sizeof(sk)); return 1; }
    uint64_t start = monotonic_time_ns();
    int rc = mlkem_dec(ss, ct, sk);
    uint64_t end = monotonic_time_ns();
    wipe(sk, sizeof(sk));
    if (rc != 0) {
        fprintf(stderr, "ML-KEM-512 decapsulation failed (code %d)\n", rc);
        wipe(ss, sizeof(ss)); return 1;
    }
    if (!ensure_directory("exchange", 0700) ||
        !write_file("exchange/client_shared_secret.bin", ss, sizeof(ss), 1)) {
        wipe(ss, sizeof(ss)); return 1;
    }
    puts("Client decapsulation: SUCCESS (32-byte shared secret written)");
    print_elapsed_us("Client decapsulation", start, end);
    wipe(ss, sizeof(ss));
    return 0;
}

static int verify(void)
{
    unsigned char server[SS_BYTES], client[SS_BYTES];
    if (!read_file_exact("exchange/server_shared_secret.bin", server, sizeof(server))) return 1;
    if (!read_file_exact("exchange/client_shared_secret.bin", client, sizeof(client))) {
        wipe(server, sizeof(server));
        return 1;
    }
    uint64_t start = monotonic_time_ns();
    volatile unsigned int diff = 0;
    for (size_t i = 0; i < sizeof(server); ++i) diff |= (unsigned int)(server[i] ^ client[i]);
    uint64_t end = monotonic_time_ns();
    wipe(server, sizeof(server)); wipe(client, sizeof(client));
    if (diff != 0) {
        puts("Shared secret comparison: MISMATCH");
        print_elapsed_us("Shared secret comparison", start, end);
        return 1;
    }
    puts("Shared secret comparison: MATCH");
    puts("Interoperability test: PASSED");
    print_elapsed_us("Shared secret comparison", start, end);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s {keygen|decapsulate|verify}\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "keygen") == 0) return keygen();
    if (strcmp(argv[1], "decapsulate") == 0) return decapsulate();
    if (strcmp(argv[1], "verify") == 0) return verify();
    fprintf(stderr, "Unknown command: %s\n", argv[1]);
    return 2;
}
