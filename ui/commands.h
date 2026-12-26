#ifndef COMMANDS_H
#define COMMANDS_H

#include "../utils/utilities.h"
#include "userInterface.h"
#include "../config/configRealm.h"
#include "../network/network.h"
#include "../management/pledgeManager.h"

void splitCommand(char* command, char*** splited_command);
void freeSplitedCommand(char*** splited_command);
void* commandLoopThread(void* arg);

void* envoyListenerThread(void* arg);


void listProducts(Realm* realm);
void listRealms(Realm* realm);

void manageListCommand(char** splited_command, Realm* realm);
int manageStartCommand(char** splited_command, Realm* realm);
void manageEnvoyCommand(char** splited_command, Realm* realm);
void managePledgeCommand(char** splited_command, Realm* realm);

void finishProgram(Realm* realm);

int executeCommand(char* command, Realm* realm);

// Envoy functions
int pledgeRealm(Realm* realm, char* realm_dest, char* img_url, Route dest_route);
int listProductsFromAlly(Realm* realm, char* realm_name, Route ally_route);


#endif 