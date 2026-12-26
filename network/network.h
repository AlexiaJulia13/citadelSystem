#ifndef _NETWORK_H_
#define _NETWORK_H_

#include "../management/inventory.h"
#include "trama.h"
#include "../management/pledgeManager.h"
#include "../management/productsManager.h"
#include "envoy.h"

#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <inttypes.h>
#include <stdlib.h>
#include <sys/time.h>

#define ERR_CODE_SOCKET -1
#define ERR_SOCKET "ERROR: Cannot create the socket\n"
#define ERR_CONV_IP "ERROR: Cannot convert the IP\n"
#define ERR_BIND "ERROR: Cannot vinculate with the port. Not possible to do the forwarding.\n"
#define ERR_ACCEPT "ERROR in accepting connection\n"
#define MAX_CONN 8

#define PLEDGE_REALM 1
#define PLEDGE_ACCEPT 2
#define PLEDGE_REJECT 3

typedef struct {
    int fd_client;
    Realm* realm;
} HandleConnectionArgs;

int openClientConn(char *ip, int port);
int openListenConn(char* ip, int port);
void* handle_connection(void* arg);
void ctrlC_cleanupSocket(void* arg);
void* listenerThread(void* arg);

Trama createTrama(char type, Realm* realm, char* dest_kingdom, char* data);
void write_all(int fd, Trama* trama);

Route findRoute(Realm* realm, char* realm_name);

void makeAliat(Realm* realm, char* realm_dest, Route dest_route);

int isAcceptedPledge(Maester* maester, char* realm_name);
int isRejectedPledge(Maester* maester, char * realm_name);
int requestedPledgeStatus(Maester* maester, char* realm_dest);

void sendSigilFile(char* dest_kingdom, char* img_path, char* ip, char* port, Realm* realm);

void parseRoute(char* origin, char** ip_origin, char** port_origin);

int timeoutPassed(Maester* maester, char* realm_name);
void removeRequestedPledge(Maester* maester, char* realm_name);
void recordRequestedPledge(Maester* maester, char* realm_dest);

int sendTramaAsClient(Route route,Trama* trama_to_send);
void modifyLastConnCmd(Realm* realm, int cmd);

void addPendingList(Maester* maester, char* origin_realm_name);

void sendAckPledge(Realm* realm, char* dest_route);
void sendAck32Pledge(Realm* realm, int accepted, char* ip_port);
void sendNack(char* dest_route_str, char* realm_name);

int getMd5sum(char* filename, char** md5sum);
long getFilesize(char* filename);

void sendDisconnect(Realm* realm);

int sendShoppingList(char* dest_kingdom, char* ip, char* port_str, char* list_path, Realm* realm);
void sendStockFile(Realm* realm, char* dest_kingdom, char* stock_filepath);


#endif 