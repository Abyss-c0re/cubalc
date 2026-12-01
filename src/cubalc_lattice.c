/* CubalC ML-KEM-512 wrapper. Matrix frames stay SMX2. */
#define _POSIX_C_SOURCE 200809L
#include "cubalc_lattice.h"
#include "cubalc_platform.h"
#include "kem.h"
#include "cubalc_lattice_kat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(CUBALC_OS_WINDOWS)
#include <poll.h>
#endif

_Static_assert(PQCLEAN_MLKEM512_CLEAN_CRYPTO_PUBLICKEYBYTES == CUBALC_LATTICE_PK,
               "ML-KEM-512 public key size");
_Static_assert(PQCLEAN_MLKEM512_CLEAN_CRYPTO_SECRETKEYBYTES == CUBALC_LATTICE_SK,
               "ML-KEM-512 secret key size");
_Static_assert(PQCLEAN_MLKEM512_CLEAN_CRYPTO_CIPHERTEXTBYTES == CUBALC_LATTICE_CT,
               "ML-KEM-512 ciphertext size");
_Static_assert(PQCLEAN_MLKEM512_CLEAN_CRYPTO_BYTES == CUBALC_LATTICE_SS,
               "ML-KEM-512 shared secret size");

static void wipe(void *p, size_t n) {
  if (p && n) memset(p, 0, n);
}

static void lat_err(cubalc_smx_ctx *ctx, const char *msg) {
  if (!ctx) return;
  snprintf(ctx->last_err, sizeof ctx->last_err, "%s", msg ? msg : "lattice");
}

int cubalc_smx_lattice_enabled(void) {
  const char *e = getenv("CUBALC_SMX_LATTICE");
  if (!e || !e[0]) return 0;
  if (e[0] == '0' && e[1] == 0) return 0;
  if (strcmp(e, "false") == 0 || strcmp(e, "no") == 0 || strcmp(e, "off") == 0)
    return 0;
  return 1;
}

int cubalc_lattice_keypair(uint8_t pk[CUBALC_LATTICE_PK],
                           uint8_t sk[CUBALC_LATTICE_SK]) {
  if (!pk || !sk) return -1;
  return PQCLEAN_MLKEM512_CLEAN_crypto_kem_keypair(pk, sk);
}

int cubalc_lattice_enc(uint8_t ct[CUBALC_LATTICE_CT],
                       uint8_t ss[CUBALC_LATTICE_SS],
                       const uint8_t pk[CUBALC_LATTICE_PK]) {
  if (!ct || !ss || !pk) return -1;
  return PQCLEAN_MLKEM512_CLEAN_crypto_kem_enc(ct, ss, pk);
}

int cubalc_lattice_dec(uint8_t ss[CUBALC_LATTICE_SS],
                       const uint8_t ct[CUBALC_LATTICE_CT],
                       const uint8_t sk[CUBALC_LATTICE_SK]) {
  if (!ss || !ct || !sk) return -1;
  return PQCLEAN_MLKEM512_CLEAN_crypto_kem_dec(ss, ct, sk);
}

static int enc_derand(uint8_t ct[CUBALC_LATTICE_CT],
                      uint8_t ss[CUBALC_LATTICE_SS],
                      const uint8_t pk[CUBALC_LATTICE_PK],
                      const uint8_t coins[32]) {
  return PQCLEAN_MLKEM512_CLEAN_crypto_kem_enc_derand(ct, ss, pk, coins);
}

int cubalc_lattice_agree(cubalc_smx_ctx *ctx) {
  uint8_t pk[CUBALC_LATTICE_PK];
  uint8_t sk[CUBALC_LATTICE_SK];
  uint8_t ct[CUBALC_LATTICE_CT];
  uint8_t a[CUBALC_LATTICE_SS], b[CUBALC_LATTICE_SS];
  int rc = -1;
  if (!ctx) return -1;
  if (!ctx->key_ok)
    cubalc_smx_ctx_init(ctx);
  if (cubalc_lattice_keypair(pk, sk) != 0) {
    lat_err(ctx, "lattice_rng");
    return -1;
  }
  if (cubalc_lattice_enc(ct, a, pk) != 0) {
    lat_err(ctx, "lattice_encaps");
    goto out;
  }
  if (cubalc_lattice_dec(b, ct, sk) != 0) {
    lat_err(ctx, "lattice_decaps");
    goto out;
  }
  if (memcmp(a, b, CUBALC_LATTICE_SS) != 0) {
    lat_err(ctx, "lattice_ss_mismatch");
    goto out;
  }
  if (cubalc_smx_install_kem_ss(ctx, a) != 0) {
    lat_err(ctx, "lattice_install");
    goto out;
  }
  rc = 0;
out:
  wipe(sk, sizeof sk);
  wipe(a, sizeof a);
  wipe(b, sizeof b);
  wipe(ct, sizeof ct);
  return rc;
}

static void put_u16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
  p[2] = (uint8_t)(v >> 16);
  p[3] = (uint8_t)(v >> 24);
}

static uint16_t get_u16(const uint8_t *p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t get_u32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int send_lat(int fd, uint16_t kind, const uint8_t *body, uint32_t blen) {
  uint8_t buf[12 + CUBALC_LATTICE_PK];
  if (!body || blen > CUBALC_LATTICE_PK) return -1;
  /* u32le magic 0x43424C43, same CBLC value as SMX2 on a little-endian host. */
  buf[0] = 0x43;
  buf[1] = 0x4c;
  buf[2] = 0x42;
  buf[3] = 0x43;
  put_u16(buf + 4, (uint16_t)CUBALC_PROTO_SMX_LATTICE);
  put_u16(buf + 6, kind);
  put_u32(buf + 8, blen);
  memcpy(buf + 12, body, blen);
  return cubalc_smx_send_frame(fd, buf, 12u + blen);
}

static int lattice_wait_ms(void) {
  const char *e = getenv("CUBALC_P2P_TIMEOUT");
  int ms = 5000;
  if (e && e[0]) ms = atoi(e);
  if (ms <= 0) ms = 5000;
  if (ms > 600000) ms = 600000;
  return ms;
}

static int recv_lat(int fd, uint16_t kind, uint8_t *body, uint32_t blen) {
  uint8_t buf[12 + CUBALC_LATTICE_PK];
  size_t n = 0;
  if (!body) return -1;
#if !defined(CUBALC_OS_WINDOWS)
  {
    struct pollfd pfd;
    int pr;
    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    pr = poll(&pfd, 1, lattice_wait_ms());
    if (pr == 0) return -2;
    if (pr < 0) return -1;
  }
#else
  (void)lattice_wait_ms;
#endif
  if (cubalc_smx_recv_frame(fd, buf, sizeof buf, &n) != 0) return -1;
  if (n < 12u + blen) return -1;
  if (buf[0] != 0x43 || buf[1] != 0x4c || buf[2] != 0x42 || buf[3] != 0x43)
    return -1;
  if (get_u16(buf + 4) != (uint16_t)CUBALC_PROTO_SMX_LATTICE) return -1;
  if (get_u16(buf + 6) != kind) return -1;
  if (get_u32(buf + 8) != blen) return -1;
  memcpy(body, buf + 12, blen);
  return 0;
}

int cubalc_smx_lattice_handshake_serve(int fd, cubalc_smx_ctx *ctx) {
  uint8_t pk[CUBALC_LATTICE_PK];
  uint8_t sk[CUBALC_LATTICE_SK];
  uint8_t ct[CUBALC_LATTICE_CT];
  uint8_t ss[CUBALC_LATTICE_SS];
  int rc = -1;
  if (!ctx || fd < 0) return -1;
  if (cubalc_lattice_keypair(pk, sk) != 0) {
    lat_err(ctx, "lattice_rng");
    return -1;
  }
  if (send_lat(fd, 1, pk, CUBALC_LATTICE_PK) != 0) {
    lat_err(ctx, "lattice_offer_send");
    goto out;
  }
  {
    int rr = recv_lat(fd, 2, ct, CUBALC_LATTICE_CT);
    if (rr != 0) {
      lat_err(ctx, rr == -2 ? "lattice_timeout" : "lattice_bad_ct");
      goto out;
    }
  }
  if (cubalc_lattice_dec(ss, ct, sk) != 0) {
    lat_err(ctx, "lattice_decaps");
    goto out;
  }
  if (cubalc_smx_install_kem_ss(ctx, ss) != 0) {
    lat_err(ctx, "lattice_install");
    goto out;
  }
  rc = 0;
out:
  wipe(sk, sizeof sk);
  wipe(ss, sizeof ss);
  wipe(ct, sizeof ct);
  return rc;
}

int cubalc_smx_lattice_handshake_dial(int fd, cubalc_smx_ctx *ctx) {
  uint8_t pk[CUBALC_LATTICE_PK];
  uint8_t ct[CUBALC_LATTICE_CT];
  uint8_t ss[CUBALC_LATTICE_SS];
  int rc = -1;
  if (!ctx || fd < 0) return -1;
  {
    int rr = recv_lat(fd, 1, pk, CUBALC_LATTICE_PK);
    if (rr != 0) {
      lat_err(ctx, rr == -2 ? "lattice_timeout" : "lattice_bad_offer");
      return -1;
    }
  }
  if (cubalc_lattice_enc(ct, ss, pk) != 0) {
    lat_err(ctx, "lattice_encaps");
    goto out;
  }
  if (send_lat(fd, 2, ct, CUBALC_LATTICE_CT) != 0) {
    lat_err(ctx, "lattice_ct_send");
    goto out;
  }
  if (cubalc_smx_install_kem_ss(ctx, ss) != 0) {
    lat_err(ctx, "lattice_install");
    goto out;
  }
  rc = 0;
out:
  wipe(ss, sizeof ss);
  wipe(ct, sizeof ct);
  return rc;
}

int cubalc_lattice_selftest(char *err, size_t err_n) {
  uint8_t ct[CUBALC_LATTICE_CT];
  uint8_t ss[CUBALC_LATTICE_SS];
  uint8_t pk[CUBALC_LATTICE_PK];
  uint8_t sk[CUBALC_LATTICE_SK];
  uint8_t ss2[CUBALC_LATTICE_SS];
  uint8_t bad[CUBALC_LATTICE_CT];
  uint8_t rej[CUBALC_LATTICE_SS];
  cubalc_smx_ctx ctx;
  if (enc_derand(ct, ss, CUBALC_LATTICE_KAT_PK, CUBALC_LATTICE_KAT_M) != 0) {
    if (err && err_n) snprintf(err, err_n, "kat_enc");
    return -1;
  }
  if (memcmp(ct, CUBALC_LATTICE_KAT_CT, CUBALC_LATTICE_CT) != 0 ||
      memcmp(ss, CUBALC_LATTICE_KAT_SS, CUBALC_LATTICE_SS) != 0) {
    if (err && err_n) snprintf(err, err_n, "kat_mismatch");
    wipe(ss, sizeof ss);
    return -1;
  }
  if (cubalc_lattice_keypair(pk, sk) != 0) {
    if (err && err_n) snprintf(err, err_n, "keypair");
    return -1;
  }
  if (cubalc_lattice_enc(ct, ss, pk) != 0 ||
      cubalc_lattice_dec(ss2, ct, sk) != 0 ||
      memcmp(ss, ss2, CUBALC_LATTICE_SS) != 0) {
    if (err && err_n) snprintf(err, err_n, "roundtrip");
    wipe(sk, sizeof sk);
    wipe(ss, sizeof ss);
    wipe(ss2, sizeof ss2);
    return -1;
  }
  memcpy(bad, ct, sizeof bad);
  bad[0] ^= 0x01;
  if (cubalc_lattice_dec(rej, bad, sk) != 0 ||
      memcmp(rej, ss, CUBALC_LATTICE_SS) == 0) {
    if (err && err_n) snprintf(err, err_n, "reject");
    wipe(sk, sizeof sk);
    wipe(ss, sizeof ss);
    wipe(rej, sizeof rej);
    return -1;
  }
  memset(&ctx, 0, sizeof ctx);
  memcpy(ctx.key, "lab-psk-not-a-demo-key-32bytes!", 32);
  ctx.key_ok = 1;
  ctx.key_demo = 0;
  if (cubalc_smx_install_kem_ss(&ctx, ss) != 0 || !ctx.lattice_ok || !ctx.hybrid ||
      memcmp(ctx.key, ss, 32) == 0) {
    if (err && err_n) snprintf(err, err_n, "hybrid");
    wipe(sk, sizeof sk);
    wipe(ss, sizeof ss);
    wipe(ctx.key, sizeof ctx.key);
    return -1;
  }
  memset(&ctx, 0, sizeof ctx);
  ctx.key_ok = 1;
  ctx.key_demo = 1;
  memset(ctx.key, 0xc3, sizeof ctx.key);
  if (cubalc_smx_install_kem_ss(&ctx, ss) != 0 || ctx.hybrid ||
      memcmp(ctx.key, ss, 32) != 0) {
    if (err && err_n) snprintf(err, err_n, "demo_not_mixed");
    wipe(sk, sizeof sk);
    wipe(ss, sizeof ss);
    return -1;
  }
  wipe(sk, sizeof sk);
  wipe(ss, sizeof ss);
  wipe(ss2, sizeof ss2);
  wipe(rej, sizeof rej);
  wipe(ctx.key, sizeof ctx.key);
  if (err && err_n) err[0] = 0;
  return 0;
}
