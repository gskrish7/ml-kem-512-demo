#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
mkdir -p "$test_dir/keys" "$test_dir/exchange"
cd "$test_dir"

client="$project_dir/build/mlkem_client"
server="$project_dir/build/mlkem_server"
fail() { echo "FAIL: $*" >&2; exit 1; }
expect_failure() {
    if "$@" >/dev/null 2>&1; then fail "expected failure: $*"; fi
}
expect_mismatch() {
    if "$client" verify >verify.out 2>&1; then fail "expected shared-secret mismatch"; fi
    grep -q 'Shared secret comparison: MISMATCH' verify.out || fail "mismatch was not reported"
}

"$client" keygen >/dev/null
"$server" encapsulate >/dev/null
"$client" decapsulate >/dev/null
"$client" verify
server_secret=$(od -An -v -tx1 exchange/server_shared_secret.bin | tr -d ' \n')
client_secret=$(od -An -v -tx1 exchange/client_shared_secret.bin | tr -d ' \n')
printf 'Server shared secret: %s\n' "$server_secret"
printf 'Client shared secret: %s\n' "$client_secret"
[ "$server_secret" = "$client_secret" ] || fail "positive interoperability secrets differ"
echo 'PASS: positive interoperability flow'

# Alter one ciphertext byte. Implicit rejection may succeed; the secret must differ.
first=$(od -An -tu1 -N1 exchange/ciphertext.bin | tr -d ' ')
next=$(((first + 1) % 256))
octal=$(printf '%03o' "$next")
printf "\\$octal" | dd of=exchange/ciphertext.bin bs=1 seek=0 conv=notrunc 2>/dev/null
"$client" decapsulate >/dev/null
expect_mismatch
echo 'PASS: modified ciphertext produces a nonmatching secret'

# A second valid keypair must not recover the original server secret.
"$client" keygen >/dev/null
"$client" decapsulate >/dev/null
expect_mismatch
echo 'PASS: incorrect private key produces a nonmatching secret'

# Exact encoded lengths and missing inputs are checked before crypto calls.
head -c 799 keys/public_key.bin >keys/public_key.short
mv keys/public_key.short keys/public_key.bin
expect_failure "$server" encapsulate
echo 'PASS: invalid public-key length is rejected'

"$client" keygen >/dev/null
head -c 1631 keys/private_key.bin >keys/private_key.short
mv keys/private_key.short keys/private_key.bin
expect_failure "$client" decapsulate
echo 'PASS: invalid private-key length is rejected'

"$client" keygen >/dev/null
"$server" encapsulate >/dev/null
head -c 767 exchange/ciphertext.bin >exchange/ciphertext.short
mv exchange/ciphertext.short exchange/ciphertext.bin
expect_failure "$client" decapsulate
echo 'PASS: invalid ciphertext length is rejected'

rm exchange/ciphertext.bin
expect_failure "$client" decapsulate
echo 'PASS: missing ciphertext is rejected'

rm keys/private_key.bin
expect_failure "$client" decapsulate
echo 'PASS: missing private key is rejected'

rm keys/public_key.bin
expect_failure "$server" encapsulate
echo 'PASS: missing public key is rejected'
