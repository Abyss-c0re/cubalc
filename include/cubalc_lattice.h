/* ML-KEM-512 session agreement for State Matrix exchange.
 * FIPS 203. Public-domain PQClean clean implementation.
 * The matrix frame stays SMX2 (HMAC-SHA256). This only agrees the key.
 * Key material is never logged.
 */
#ifndef CUBALC_LATTICE_H
#define CUBALC_LATTICE_H
#include "cubalc_smx.h"
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define CUBALC_LATTICE_SCHEME "ML-KEM-512"
#define CUBALC_LATTICE_PK     800
#define CUBALC_LATTICE_SK     1632
#define CUBALC_LATTICE_CT     768
#define CUBALC_LATTICE_SS     32

/* 1 when CUBALC_SMX_LATTICE is set and not 0/false/no/off. */
int cubalc_smx_lattice_enabled(void);

int cubalc_lattice_keypair(uint8_t pk[CUBALC_LATTICE_PK],
                           uint8_t sk[CUBALC_LATTICE_SK]);
int cubalc_lattice_enc(uint8_t ct[CUBALC_LATTICE_CT],
                       uint8_t ss[CUBALC_LATTICE_SS],
                       const uint8_t pk[CUBALC_LATTICE_PK]);
int cubalc_lattice_dec(uint8_t ss[CUBALC_LATTICE_SS],
                       const uint8_t ct[CUBALC_LATTICE_CT],
                       const uint8_t sk[CUBALC_LATTICE_SK]);

/* In-process agree: keygen, encaps, decaps, install session on ctx.
 * A real (non-demo) PSK already in ctx is mixed in. Returns 0 on match. */
int cubalc_lattice_agree(cubalc_smx_ctx *ctx);

/* TCP/UNIX peer handshake on an already-connected fd.
 * serve sends the public key; dial encapsulates and returns the ciphertext.
 * Both install the same session key. */
int cubalc_smx_lattice_handshake_serve(int fd, cubalc_smx_ctx *ctx);
int cubalc_smx_lattice_handshake_dial(int fd, cubalc_smx_ctx *ctx);

/* OpenSSL ML-KEM-512 encaps vector 0, plus a live round-trip and rejection. */
int cubalc_lattice_selftest(char *err, size_t err_n);

#ifdef __cplusplus
}
#endif
#endif
