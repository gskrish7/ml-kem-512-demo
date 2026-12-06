# ML-KEM-512 Interoperability POC

This Linux C proof of concept generates ML-KEM-512 keys with `mlkem-native`, encapsulates a shared secret with OpenSSL 3.5 EVP, then decapsulates it with `mlkem-native`. It follows the small, file-based executable layout of the adjacent `ml-dsa-44-demo` project. It is a proof of concept, not a production networking application.

ML-KEM is a key encapsulation mechanism. The server creates a ciphertext and shared secret through encapsulation; it does not encrypt arbitrary data. ML-KEM-512 is specified by [NIST FIPS 203](https://csrc.nist.gov/pubs/fips/203/final).

## Dependencies

- Linux, GCC, and CMake 3.20 or later
- OpenSSL 3.5 or later with ML-KEM-512 EVP support
- `mlkem-native` in `external/mlkem-native/` (included as a Git submodule)

The cryptographic dependencies remain independent: `mlkem_client` uses mlkem-native without OpenSSL, while `mlkem_server` uses OpenSSL Crypto without mlkem-native. Both link the small shared POSIX file and timing utility. The client supplies mlkem-native's required `randombytes()` function using Linux `getrandom()`.

## Build

```sh
git submodule update --init --recursive
cmake -S . -B build
cmake --build build
```

## Use

Run each command from the project root:

```sh
./build/mlkem_client keygen
./build/mlkem_server encapsulate
./build/mlkem_client decapsulate
./build/mlkem_client verify
```

The fixed files make the client/server handoff easy to inspect:

| Artifact | Size | Permissions |
|---|---:|---:|
| `keys/public_key.bin` | 800 bytes | ordinary file |
| `keys/private_key.bin` | 1,632 bytes | `0600` |
| `exchange/ciphertext.bin` | 768 bytes | ordinary file |
| `exchange/server_shared_secret.bin` | 32 bytes | `0600` |
| `exchange/client_shared_secret.bin` | 32 bytes | `0600` |

The server reads only the public key. Shared-secret files are created solely to verify this POC and must not be used as a production key-storage mechanism. The client and server executables do not print private keys or shared secrets; `tests/run_tests.sh` prints the two shared secrets in hex for this POC's positive interoperability demonstration. `keys/` and `exchange/` are ignored by Git.

The binaries report key generation, encapsulation, decapsulation, and comparison durations in microseconds. Each duration measures only the cryptographic call or comparison loop, excluding file access and, for encapsulation, public-key import. Timing uses `CLOCK_MONOTONIC`; observed values depend on the host and are not performance claims.

Successful verification prints `Shared secret comparison: MATCH` and `Interoperability test: PASSED`. A malformed input, crypto failure, or shared-secret mismatch exits nonzero.

On the available Linux host with OpenSSL 3.5.5, one successful run reported 76.655 us for key generation, 284.501 us for encapsulation, 106.522 us for decapsulation, and 0.151 us for comparison. This is one observed run, not a benchmark. The positive four-command flow passed; the negative script passed all eight checks listed below.

## Negative checks

Run the isolated positive and negative checks with:

```sh
./tests/run_tests.sh
```

The script first runs the positive workflow and prints both shared secrets in hex to demonstrate that they match. It then checks a modified ciphertext, a different valid private key, invalid public/private/ciphertext lengths, and missing files. ML-KEM implicit rejection can return a secret successfully for modified ciphertext; the expected result is a shared-secret mismatch, not necessarily an API error. Malformed sizes and missing files must fail before the crypto call.

## Timing and portability

This is Linux-only today: file utilities use POSIX calls and the client's RNG uses `getrandom()`. For STM32 work, provide a hardware RNG implementation at the `randombytes()` boundary, adapt key storage to the device's protected flash arrangement, and measure RAM, stack, flash footprint, and execution time on the target. UART or Ethernet transport and integration into a secure protocol would also need implementation and testing. No STM32 compatibility is claimed.

## Limitations

- Files are the only client/server handoff; there are no sockets or concurrency.
- The POC stores both shared secrets to make interoperability verification explicit.
- It has not been built or measured on an embedded target.
