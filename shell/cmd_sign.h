#ifndef CMD_SIGN_H
#define CMD_SIGN_H

#include "keyring.h"
#include "cmd_keys.h"   /* CMD_OK et CMD_ERR_USAGE */

int cmd_signtext(KeyRing *kr, int argc, char **argv);
int cmd_verifysign(KeyRing *kr, int argc, char **argv);

#endif