#ifndef _GLOBALS_H_
#define _GLOBALS_H_

#include <pthread.h>
#include "utils/semaphore.h"

#define TIMEOUT 120 //TIMEOUT de 120 segundos

// Struct per a les pipes dels envoys
typedef struct {
    int mission_type;
    char realm_target[50];
    char ip[20];
    char port[10];
    char extra_data[100];
} MissionPacket;

typedef struct {
    int envoy_id;
    int result;
} ResponsePacket;

typedef struct {
    char* dest_realm_name;
    time_t timestamp;
    int isAccepted; // 1 = accepted, 0 = pending, -1 = rejected
} RequestedPledge;

typedef struct {
    char* origin_realm_name;
    char* origin_ip_port;
    char* sigil_name;

    char* md5sum;
    int fileSize;
    int current_fileSize;
    int isAccepted; //1 = accepted, 0 = pending, -1 = rejected
} PendingPledge;

typedef struct {
    char* filename;
    char* md5sum;
    long fileSize;
    long current_fileSize;
} PendingList;

typedef struct {
    char* kingdom;
    char* ip;
    char* port;
    int aliat; //1 = si, 0 = no     //protect
    int list_products_done; //1 = ya se ha hecho LIST PRODUCTS, 0 = no //protect
} Route;

typedef struct {
    int id;
    pid_t pid;
    int fd_to_fill;
    PendingList* list_info; 
    int ocupat; //NO_OCUPAT = 0, OCUPAT = 1     //protect
    int mission_type; //CAP = 0, PLEDGE = 1, TRADE = 2, PRODUCTS = 3, SORTIR_TIMEOUT = 4
    char* realm_target; 
} Envoy;

typedef struct {
    char* kingdom;
    char* user_dir;
    char* listening_ip;
    char* listening_port;

    int num_routes;
    Route *routes;
    
    RequestedPledge* requested_pledges;
    int num_requested_pledges;

    //Protect
    PendingPledge* pending_pledges;
    int num_pending_pledges;

    //Protect
    PendingList* received_lists; 
    int num_shopping_lists; 

    //Protect
    Envoy* envoys;
    int num_envoys;
    
    int fd_read;
    int fd_write;

    semaphore* envoy_mission_sems;
    pthread_mutex_t pledge_mutex;

    pthread_mutex_t envoy_mutex;
    pthread_mutex_t shoppingLists_mutex;
    pthread_mutex_t inventory_mutex; 
    int in_trade_mode;
} Maester;

typedef struct {
    char name[100];
    int amount;
    float weight;
} Product;

typedef struct {
    int num_products;
    Product* products;
} Inventory;

typedef struct {
    Maester maester;
    Inventory inventory;
} Realm;

#endif
