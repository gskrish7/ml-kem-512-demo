#define _POSIX_C_SOURCE 200809L
#include "file_io.h"
#include "timing.h"

#include <openssl/core_names.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/params.h>
#include <stdio.h>
#include <string.h>

#define PK_BYTES 800
#define CT_BYTES 768
#define SS_BYTES 32

static void wipe(void *ptr, size_t size)
{
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (size-- != 0) *p++ = 0;
}

static int encapsulate(void)
{
    unsigned char pk[PK_BYTES], ct[CT_BYTES], ss[SS_BYTES];
    if (!read_file_exact("keys/public_key.bin", pk, sizeof(pk))) return 1;
    if (!ensure_directory("exchange", 0700)) return 1;

    EVP_PKEY_CTX *import_ctx = EVP_PKEY_CTX_new_from_name(NULL, "ML-KEM-512", NULL);
    EVP_PKEY *key = NULL;
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PUB_KEY, pk, sizeof(pk)),
        OSSL_PARAM_construct_end()
    };
    int ok = import_ctx != NULL && EVP_PKEY_fromdata_init(import_ctx) == 1 &&
             EVP_PKEY_fromdata(import_ctx, &key, EVP_PKEY_PUBLIC_KEY, params) == 1;
    EVP_PKEY_CTX_free(import_ctx);
    if (!ok) {
        fprintf(stderr, "OpenSSL ML-KEM-512 public key import failed\n");
        ERR_print_errors_fp(stderr); EVP_PKEY_free(key); return 1;
    }

    EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new(key, NULL);
    if (ctx == NULL || EVP_PKEY_encapsulate_init(ctx, NULL) != 1) {
        fprintf(stderr, "OpenSSL ML-KEM-512 encapsulation initialization failed\n");
        ERR_print_errors_fp(stderr); EVP_PKEY_CTX_free(ctx); EVP_PKEY_free(key); return 1;
    }
    size_t ct_len = sizeof(ct), ss_len = sizeof(ss);
    uint64_t start = monotonic_time_ns();
    ok = EVP_PKEY_encapsulate(ctx, ct, &ct_len, ss, &ss_len) == 1;
    uint64_t end = monotonic_time_ns();
    EVP_PKEY_CTX_free(ctx); EVP_PKEY_free(key);
    if (!ok || ct_len != sizeof(ct) || ss_len != sizeof(ss)) {
        fprintf(stderr, "OpenSSL ML-KEM-512 encapsulation failed\n");
        ERR_print_errors_fp(stderr); wipe(ss, sizeof(ss)); return 1;
    }
    if (!write_file("exchange/ciphertext.bin", ct, sizeof(ct), 0) ||
        !write_file("exchange/server_shared_secret.bin", ss, sizeof(ss), 1)) {
        wipe(ss, sizeof(ss));
        return 1;
    }
    puts("Server encapsulation: SUCCESS");
    printf("Ciphertext: %zu bytes; shared secret: %zu bytes\n", sizeof(ct), sizeof(ss));
    print_elapsed_us("Server encapsulation", start, end);
    wipe(ss, sizeof(ss));
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2 || strcmp(argv[1], "encapsulate") != 0) {
        fprintf(stderr, "Usage: %s encapsulate\n", argv[0]);
        return 2;
    }
    return encapsulate();
}
