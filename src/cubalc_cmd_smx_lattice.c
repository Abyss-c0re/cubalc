/* CubalC CLI smx-lattice — ML-KEM-512 known answer + round trip. */
#include "cubalc_cmd_smx_lattice.h"
#include "cubalc_lattice.h"
#include <stdio.h>

int cubalc_cmd_smx_lattice(void) {
  char err[96];
  if (cubalc_lattice_selftest(err, sizeof err) != 0) {
    printf("{\"ok\":false,\"cmd\":\"smx-lattice\",\"scheme\":\"%s\","
           "\"error\":\"%s\"}\n",
           CUBALC_LATTICE_SCHEME, err[0] ? err : "fail");
    return 1;
  }
  printf("{\"ok\":true,\"cmd\":\"smx-lattice\",\"scheme\":\"%s\","
         "\"proto\":%d,\"pk\":%d,\"sk\":%d,\"ct\":%d,\"ss\":%d,"
         "\"kat\":\"openssl-mlkem512-encap-0\",\"reject\":true,"
         "\"hybrid\":true,\"demo_not_mixed\":true}\n",
         CUBALC_LATTICE_SCHEME, CUBALC_PROTO_SMX_LATTICE,
         CUBALC_LATTICE_PK, CUBALC_LATTICE_SK,
         CUBALC_LATTICE_CT, CUBALC_LATTICE_SS);
  return 0;
}
