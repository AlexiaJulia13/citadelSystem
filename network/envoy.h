#ifndef _ENVOY_H_
#define _ENVOY_H_

#define _GNU_SOURCE
#include "../globals.h"
#include "../utils/utilities.h"
#include "../ui/commands.h"
#include "../management/inventory.h"

#define CONNECTION_ERROR -2
#define NON_DISPONIBLE -1

#define CONTINUE_MISSION 100
#define ABORT_MISSION 101
//TRADE and LIST PRODUCTS
#define ALLY_NOT_AUTHENTICATED 200
//TRADE MISSION
#define TRADE_VALIDATION_OK 300
#define TRADE_VALIDATION_PRODUCT_NOT_FOUND 301
#define TRADE_VALIDATION_NOT_ENOUGH 302
//LIST PRODUCTS 
#define LIST_PRODUCTS_OK 400
#define LIST_PRODUCTS_KO 401

void initEnvoys(Realm* realm);
void* envoyListenerThread(void* arg);
void killEnvoys(Realm* realm);
void freeEnvoy(Realm* realm, int envoy_id);

void notifyMidMissionEnvoyResult(Realm* realm, int envoy_id, int result_id); 
void continueEnvoyMission(Realm* realm, int envoy_id);
void abortEnvoyMission(Realm* realm, int envoy_id);

#endif