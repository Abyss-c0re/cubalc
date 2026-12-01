/* CubalC CLI smx-selftest — F_main peel from main · zero bloat · cube is SoT */
#define _POSIX_C_SOURCE 200809L
#include "cubalc_cmd_smx_selftest.h"
#include "cubalc.h"
#include "cubalc_smx.h"
#include "cubalc_lattice.h"
#include <stdio.h>
#include <string.h>

int cubalc_cmd_smx_selftest(void) {
  cubalc_smx_ctx ctx;
  cubalc_chain ch;
  cubalc_matrix gen;
  uint8_t frame[512];
  size_t n = 0;
  cubalc_atom out;
  char from[32], to[32];
  const char *test_key =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
  cubalc_smx_ctx_init(&ctx);
  if (cubalc_smx_load_key_hex(&ctx, test_key) != 0) {
    puts("{\"ok\":false,\"error\":\"key\"}");
    return 1;
  }
  cubalc_coord_to_matrix(
    "NEXUS_COORD v1 | from=BlackCube | type=heartbeat | hold_flash=1 |", &gen);
  cubalc_chain_from_initial(&ch, &gen, 1);
  cubalc_chain_os_aspects(&ch);
  if (cubalc_smx_seal(&ctx, &ch.cubes[0].atom, ch.cubes[0].id, ch.cubes[1].id,
                      frame, sizeof frame, &n) != 0) {
    printf("{\"ok\":false,\"error\":\"seal\",\"msg\":\"%s\"}\n", ctx.last_err);
    return 2;
  }
  if (cubalc_smx_open(&ctx, frame, n, &out, from, to, &ch.cubes[1].atom.matrix) != 0) {
    printf("{\"ok\":false,\"error\":\"open\",\"msg\":\"%s\"}\n", ctx.last_err);
    return 3;
  }
  if (cubalc_smx_open(&ctx, frame, n, &out, from, to, &ch.cubes[1].atom.matrix) == 0) {
    puts("{\"ok\":false,\"error\":\"replay_not_rejected\"}");
    return 4;
  }
  {
    char lerr[96];
    if (cubalc_lattice_selftest(lerr, sizeof lerr) != 0) {
      printf("{\"ok\":false,\"error\":\"lattice\",\"msg\":\"%s\"}\n",
             lerr[0] ? lerr : "fail");
      return 5;
    }
  }
  printf("{\"ok\":true,\"cmd\":\"smx-selftest\",\"proto\":2,\"talk\":\"binary\","
         "\"anti_replay\":true,\"hold_flash\":1,\"frame_bytes\":%zu,"
         "\"lattice\":\"%s\",\"lattice_ok\":true}\n", n, CUBALC_LATTICE_SCHEME);
  return 0;
}
