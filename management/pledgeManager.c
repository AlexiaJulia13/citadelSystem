#include "pledgeManager.h"

int findPendingPledgeIndex(Maester* maester, char* ip_port) {
    int index = -1;
    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_ip_port, ip_port) == 0) {
            index = i;
            break;  
        }
    }
    return index;  
}


int alreadyPending(char* origin_realm_name, Maester* maester) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex  
    int pending = 0;
    
    char* upper_realm_name = malloc(strlen(origin_realm_name) + 1);
    strcpy(upper_realm_name, origin_realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_realm_name, upper_realm_name) == 0) {
            pending = 1;
            break;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    ffree(upper_realm_name);
    return pending;
}

void addPendingPledge(Maester* maester, char* origin_realm_name, char* sigil_name, char* file_size, char* md5sum, char* origin_ip_port) {
    if (!alreadyPending(origin_realm_name, maester)) {
        PendingPledge newPledge;
        newPledge.origin_realm_name = malloc(strlen(origin_realm_name) + 1);
        newPledge.origin_ip_port = malloc(strlen(origin_ip_port) + 1);
        newPledge.sigil_name = malloc(strlen(sigil_name) + 1);
        newPledge.md5sum = malloc(strlen(md5sum) + 1);

        if (newPledge.origin_realm_name == NULL || newPledge.origin_ip_port == NULL || newPledge.sigil_name == NULL || newPledge.md5sum == NULL) {
            print("Malloc ha fallat a addPendingPledge.\n");
            ffree(newPledge.origin_realm_name);
            ffree(newPledge.origin_ip_port);
            ffree(newPledge.sigil_name);
            ffree(newPledge.md5sum);
            return;
        }

        strcpy(newPledge.origin_realm_name, origin_realm_name);
        strcpy(newPledge.origin_ip_port, origin_ip_port);
        strcpy(newPledge.sigil_name, sigil_name);
        strcpy(newPledge.md5sum, md5sum);
        newPledge.fileSize = atoi(file_size);
        newPledge.current_fileSize = 0;

        pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex

        PendingPledge* new_ptr = realloc(maester->pending_pledges, (maester->num_pending_pledges + 1) * sizeof(PendingPledge));
        if (new_ptr == NULL) {
            print("Realloc ha fallat a addPendingPledge.\n");
            pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
            return;
        }
        
        maester->pending_pledges = new_ptr;
        newPledge.isAccepted = 0;
        maester->pending_pledges[maester->num_pending_pledges] = newPledge;
        maester->num_pending_pledges++;

        pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    }

    int idx = findPendingPledgeIndex(maester, origin_ip_port);
    if (idx >= 0) {
        pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex
        maester->pending_pledges[idx].isAccepted = 0;
        pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    }
}

int isAcceptedPledge(Maester* maester, char* realm_name) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex

    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);
    
    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_realm_name, upper_realm_name) == 0) {
            if (maester->pending_pledges[i].isAccepted == 1) {
                pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
                ffree(upper_realm_name);
                return 1;
            } else {
                pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
                ffree(upper_realm_name);
                return 0; 
            }
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    ffree(upper_realm_name);
    return 0;
}

int isRejectedPledge(Maester* maester, char * realm_name) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex  

    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_realm_name, upper_realm_name) == 0) {
            if (maester->pending_pledges[i].isAccepted == (-1)) {
                pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
                ffree(upper_realm_name);
                return 1;
            } else {
                pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
                ffree(upper_realm_name);
                return 0; 
            }
        }
    }

    pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    ffree(upper_realm_name);
    return 0;
}

void getPendingPledgeIP(Maester* maester, char* origin_realm_name, char** pending_ip_route) {
    pthread_mutex_lock(&maester->pledge_mutex);

    char* upper_realm_name = malloc(strlen(origin_realm_name) + 1);
    strcpy(upper_realm_name, origin_realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_realm_name, upper_realm_name) == 0) {
            *pending_ip_route = malloc(strlen(maester->pending_pledges[i].origin_ip_port) + 1);
            if (*pending_ip_route != NULL) {
                strcpy(*pending_ip_route, maester->pending_pledges[i].origin_ip_port);
            }
            break;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    ffree(upper_realm_name);
}

void removePendingPledge(Maester* maester, char* realm_name, char** out_ip_port) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex
    int pos = -1;

    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_realm_name, upper_realm_name) == 0) {
            pos = i;
            break;
        }
    }

    ffree(upper_realm_name);

    if (pos < 0) {
        pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
        return;
    }


    *out_ip_port = malloc(strlen(maester->pending_pledges[pos].origin_ip_port) + 1);
    if (*out_ip_port == NULL) {
        print("Malloc ha fallat a removePendingPledge.\n");
        pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
        return;
    }
    strcpy(*out_ip_port, maester->pending_pledges[pos].origin_ip_port);

    ffree(maester->pending_pledges[pos].origin_realm_name);
    ffree(maester->pending_pledges[pos].origin_ip_port);
    ffree(maester->pending_pledges[pos].sigil_name);
    ffree(maester->pending_pledges[pos].md5sum);

    for (int i = pos; i < maester->num_pending_pledges - 1; i++) {
        maester->pending_pledges[i] = maester->pending_pledges[i + 1];
    }

    maester->num_pending_pledges--;

    if (maester->num_pending_pledges == 0) {
        ffree(maester->pending_pledges);
        maester->pending_pledges = NULL;
    } else {
        PendingPledge* new_ptr = realloc( maester->pending_pledges, maester->num_pending_pledges * sizeof(PendingPledge));

        if (new_ptr != NULL) {
            maester->pending_pledges = new_ptr;
        }
    }

    pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
}

void removePendingPledgeByIP(Maester* maester, char* ip_route) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex
    int pos = -1;

    for (int i = 0; i < maester->num_pending_pledges; i++) {
        if (strcmp(maester->pending_pledges[i].origin_ip_port, ip_route) == 0) {
            pos = i;
            break;
        }
    }

    if (pos < 0) {
        pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
        return;
    }

    ffree(maester->pending_pledges[pos].origin_realm_name);
    ffree(maester->pending_pledges[pos].origin_ip_port);
    ffree(maester->pending_pledges[pos].sigil_name);
    ffree(maester->pending_pledges[pos].md5sum);

    for (int i = pos; i < maester->num_pending_pledges - 1; i++) {
        maester->pending_pledges[i] = maester->pending_pledges[i + 1];
    }

    maester->num_pending_pledges--;

    if (maester->num_pending_pledges == 0) {
        ffree(maester->pending_pledges);
        maester->pending_pledges = NULL;
    } else {
        PendingPledge* new_ptr = realloc( maester->pending_pledges, maester->num_pending_pledges * sizeof(PendingPledge));

        if (new_ptr != NULL) {
            maester->pending_pledges = new_ptr;
        }
    }

    pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
}


//returns 1 si accepted, -1 si rejected, 0 si pending, -2 si no existe
int requestedPledgeStatus(Maester* maester, char* realm_dest) {
    pthread_mutex_lock(&maester->pledge_mutex);
    for (int i = 0; i < maester->num_requested_pledges; i++) {
        if (strcmp(maester->requested_pledges[i].dest_realm_name, realm_dest) == 0) {
            int status = maester->requested_pledges[i].isAccepted;
            pthread_mutex_unlock(&maester->pledge_mutex);
            return status;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    return -2; // no existe
}

void recordRequestedPledge(Maester* maester, char* realm_dest) {
    int status = requestedPledgeStatus(maester, realm_dest);

    if (status == -2) {
        RequestedPledge rp; 
        rp.dest_realm_name  = (char*)malloc(strlen(realm_dest) + 1);
        if (rp.dest_realm_name  == NULL) {
            print("Malloc failed! Error in pledgeRealm.\n");
            return;
        }
        strcpy(rp.dest_realm_name, realm_dest); 
        rp.isAccepted = 0; 

        pthread_mutex_lock(&maester->pledge_mutex); //!inici mutex
        
        RequestedPledge* new_ptr = realloc(maester->requested_pledges, (maester->num_requested_pledges + 1) * sizeof(RequestedPledge));
        if (new_ptr == NULL) {
            print("Realloc failed! Error in pledgeRealm.\n");
            ffree(rp.dest_realm_name);
            pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
            return;
        }

        maester->num_requested_pledges++;
        maester->requested_pledges = new_ptr;
        maester->requested_pledges[maester->num_requested_pledges - 1] = rp;
        pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
    } 

    if (status == -1) {
        pthread_mutex_lock(&maester->pledge_mutex);

        for (int i = 0; i < maester->num_requested_pledges; i++) {
            if (strcmp(maester->requested_pledges[i].dest_realm_name, realm_dest) == 0) {
                maester->requested_pledges[i].isAccepted = 0; // vuelve a PENDING
                break;
            }
        }
        pthread_mutex_unlock(&maester->pledge_mutex);
    }  
}

void removeRequestedPledge(Maester* maester, char* realm_name) {
    int pos = -1; 

    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex
    for (int i = 0; i < maester->num_requested_pledges; i++) {
        if (strcmp(maester->requested_pledges[i].dest_realm_name, realm_name) == 0) {
            pos = i; 
            break; 
        }
    }
    
    if (pos < 0) {
        pthread_mutex_unlock(&maester->pledge_mutex);//!fi mutex
        return;
    }
    
    ffree(maester->requested_pledges[pos].dest_realm_name);
    for (int i = pos; i < maester->num_requested_pledges - 1; i++) {
        maester->requested_pledges[i] = maester->requested_pledges[i + 1];
    }
    maester->num_requested_pledges--;

    if (maester->num_requested_pledges == 0) {
        ffree(maester->requested_pledges);
        maester->requested_pledges = NULL;
    } else {
        RequestedPledge* new_ptr = realloc(maester->requested_pledges, maester->num_requested_pledges * sizeof(RequestedPledge));
        if (new_ptr != NULL) {
            maester->requested_pledges = new_ptr;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex); //!fi mutex
}

int acceptRequestedPledge(Maester* maester, char* realm_responding) {
    pthread_mutex_lock(&maester->pledge_mutex);
    for (int i = 0; i < maester->num_requested_pledges; i++) {
        if (strcmp(maester->requested_pledges[i].dest_realm_name, realm_responding) == 0) {
            maester->requested_pledges[i].isAccepted = 1;
            pthread_mutex_unlock(&maester->pledge_mutex);
            return 1;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    return 0; 
}

int denyRequestedPledge(Maester* maester, char* realm_responding) {
    pthread_mutex_lock(&maester->pledge_mutex);
    for (int i = 0; i < maester->num_requested_pledges; i++) {
        if (strcmp(maester->requested_pledges[i].dest_realm_name, realm_responding) == 0) {
            maester->requested_pledges[i].isAccepted = -1;
            pthread_mutex_unlock(&maester->pledge_mutex);
            return 1;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    return 0;
}