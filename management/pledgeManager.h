#ifndef _PLEDGE_MANAGER_H_
#define _PLEDGE_MANAGER_H_

#include "../utils/utilities.h"
#include "pledgeManager.h"

void addPendingList(Maester* maester, char* origin_realm_name);

void addPendingPledge(Maester* maester, char* origin_realm_name, char* sigil_name, char* file_size, char* md5sum, char* origin_ip_port);
int findPendingPledgeIndex(Maester* maester, char* ip_port);
void removePendingPledge(Maester* maester, char* realm_name, char** out_ip_port);
void removePendingPledgeByIP(Maester* maester, char* ip_route);

int alreadyPending(char* origin_realm_name, Maester* maester);
int isAcceptedPledge(Maester* maester, char* realm_name);
int isRejectedPledge(Maester* maester, char * realm_name);
void getPendingPledgeIP(Maester* maester, char* origin_realm_name, char** pending_ip_route);

int requestedPledgeStatus(Maester* maester, char* realm_dest);
void recordRequestedPledge(Maester* maester, char* realm_dest);
void removeRequestedPledge(Maester* maester, char* realm_name);
int acceptRequestedPledge(Maester* maester, char* realm_responding);
int denyRequestedPledge(Maester* maester, char* realm_responding);
int timeoutPassed(Maester* maester, char* realm_name);

#endif