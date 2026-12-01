# Lattice session for State Matrix exchange

SMX2 still carries the matrix: CBLC header, bits, HMAC-SHA256. ML-KEM-512 (FIPS 203) only agrees the 32-byte MAC key.

| | |
|--|--|
| Scheme | ML-KEM-512 |
| Public key | 800 bytes |
| Secret key | 1632 bytes (wiped after decaps) |
| Ciphertext | 768 bytes |
| Shared secret | 32 bytes |
| Proto | `3` (`CUBALC_PROTO_SMX_LATTICE`) |
| Code | `third_party/pqclean/ml-kem-512/clean` · `src/cubalc_lattice.c` |

A lab demo key (`c3c3…`) is not mixed in. A real `CUBALC_SMX_KEY` or token is: the session key is HMAC-SHA256(psk, `SMXL` ‖ shared secret). Both peers must hold that same PSK, or neither of them.

## Language

```cubalc
SMX LATTICE
SMX TALK a b
ASSERT LATTICE_OK == 1
ASSERT SMX_OK == 1
```

`SMX KEM` and `SMX MLKEM` are the same agree step. It runs keygen, encaps, and decaps in this process and installs the session key. `LATTICE_HYBRID` is 1 only when a real PSK was mixed.

## Two peers

```bash
export CUBALC_SMX_LATTICE=1
# optional real PSK, same value on both sides:
# export CUBALC_SMX_KEY=$(openssl rand -hex 32)
```

`SMX SERVE` / `SMX DIAL` and `cubalc smx-bus serve|dial|prove|prove-tcp` then do this before the first matrix frame:

1. Listener sends its public key (kind 1).
2. Dialer encapsulates and sends the ciphertext (kind 2).
3. Both install the session key and continue with SMX2 frames.

The handshake read waits `CUBALC_P2P_TIMEOUT` milliseconds (default 5000, and never forever). A peer that is not in lattice mode fails this wait closed.

The lattice message sits in the same length prefix as a matrix frame:

```
[u32le N][ u32le magic 0x43424C43 | u16le proto=3 | u16le kind | u32le body_len | body ]
```

Kind 1 body is the public key. Kind 2 body is the ciphertext. A peer that does not set `CUBALC_SMX_LATTICE` will not speak this prefix; turn it on on both sides.

`cubalc smx-bus prove-lattice` and `prove-tcp-lattice` force the handshake for one proof.

## Check

```bash
./out/cubalc smx-lattice
./out/cubalc smx-bus prove-lattice
./out/cubalc run programs/proof/lattice_smx.cubalc
```

`smx-lattice` checks OpenSSL's ML-KEM-512 encaps vector 0, a live round trip, implicit rejection of a flipped ciphertext, hybrid mixing, and that the demo key is not mixed.
