#ifndef _CONFIG_H_
#define _CONFIG_H_

#include "../utils/utilities.h"
#include "../management/inventory.h"

Realm configRealm(char* configFile, char* stockFile);

void freeRealm(Realm* realm);

#endif