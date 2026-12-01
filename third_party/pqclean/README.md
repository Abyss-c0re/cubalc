# PQClean ML-KEM-512 (clean)

Vendored from [PQClean](https://github.com/PQClean/PQClean) `crypto_kem/ml-kem-512/clean` plus `common/fips202` and `common/randombytes`.

| Piece | Licence |
|-------|---------|
| `ml-kem-512/clean` | CC0 / public domain (`clean/LICENSE`) |
| `common/fips202.c` | public domain (Keccak / TweetFips202, noted in the file) |
| `common/randombytes.c` | MIT (Daan Sprenkels, 2017; notice kept in the file) |

CubalC calls this only to agree a 32-byte session key. State Matrix frames stay SMX2 HMAC-SHA256. Do not edit the algorithm files here; wrap them from `src/cubalc_lattice.c`.
