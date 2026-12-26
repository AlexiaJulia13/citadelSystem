#include "envoy.h"
#include <signal.h>

int g_envoy_id = -1;
int g_fd_write_pipe = -1;

//! El envoy ha desaparecido/muerto
void envoy_emergency_handler(int sig) {
    if (g_envoy_id != -1 && g_fd_write_pipe != -1) {
        ResponsePacket response;
        response.envoy_id = g_envoy_id;
        response.result = 777;

        write(g_fd_write_pipe, &response, sizeof(ResponsePacket));
    }
    
    signal(sig, SIG_DFL);
    raise(sig); 
}

void freeRealmEnvoy(Realm* realm) {
    ffree(realm->maester.kingdom);
    ffree(realm->maester.user_dir);
    ffree(realm->maester.listening_ip);
    ffree(realm->maester.listening_port);
    

    for(int i = 0; i < realm->maester.num_routes; i++){
        ffree(realm->maester.routes[i].kingdom);
        ffree(realm->maester.routes[i].ip);
        ffree(realm->maester.routes[i].port);
    }
    ffree(realm->maester.routes);

    freeInventory(&realm->inventory);
    if (realm->maester.envoys != NULL) {
        for (int i=0; i < realm->maester.num_envoys; i++) {
            if (realm->maester.envoys[i].list_info != NULL) {
                ffree(realm->maester.envoys[i].list_info->filename);
                ffree(realm->maester.envoys[i].list_info->md5sum);
                ffree(realm->maester.envoys[i].list_info);
            }
            ffree(realm->maester.envoys[i].realm_target);
        }
        ffree(realm->maester.envoys);
        ffree(realm->maester.envoy_mission_sems);
    }

}

/*
Escuchador continuo que recibe ResponsePackets de un pipe,actualiza el estado 
de los envoys en la estructura realm
*/
void* envoyListenerThread(void* arg) {
    Realm* realm = (Realm*)arg;
    ResponsePacket packet;

    while (1) {
        ssize_t bytes = read(realm->maester.fd_read, &packet, sizeof(ResponsePacket));

        //Si fin del stream de data, el hilo termina.
        if (bytes <= 0) {
            break; 
        }

        if (bytes > 0) {

            int id = packet.envoy_id;
            
            if (packet.result == 1) { //libero envoy y borro missión
                pthread_mutex_lock(&realm->maester.envoy_mutex);            
                if (id >= 0) {
                    //si tengo que actualizar el inventario! despues de un trade.
                    if (realm->maester.envoys[id].mission_type == 2) {
                        char* filename_stock = NULL;
                        asprintf(&filename_stock, "%s_stock.db", realm->maester.user_dir);
                        
                        pthread_mutex_lock(&realm->maester.inventory_mutex);
                        freeInventory(&realm->inventory);
                        realm->inventory = readInventory(filename_stock);
                        pthread_mutex_unlock(&realm->maester.inventory_mutex);

                        //print("actualizando el inventario!\n");
                        
                        ffree(filename_stock);
                    }
                    realm->maester.envoys[id].ocupat = 0;
                    realm->maester.envoys[id].mission_type = 0;
                }
                pthread_mutex_unlock(&realm->maester.envoy_mutex);
            }

            if (packet.result == -1) { // hi ha hagut un error o TIMEOUT (sobretot en el pledge)      
                if (id >= 0) {
                    pthread_mutex_lock(&realm->maester.envoy_mutex);

                    char* failed_target = NULL;
                    int failed_type = realm->maester.envoys[id].mission_type;
                    if (failed_type == 1 && realm->maester.envoys[id].realm_target != NULL) {
                        failed_target = malloc(strlen(realm->maester.envoys[id].realm_target) + 1);
                        strcpy(failed_target, realm->maester.envoys[id].realm_target);
                    }

                    realm->maester.envoys[id].ocupat = 0;
                    realm->maester.envoys[id].mission_type = 0;
                    pthread_mutex_unlock(&realm->maester.envoy_mutex);

                    if (failed_type == 1 && failed_target != NULL) {
                        denyRequestedPledge(&realm->maester, failed_target);
                    }
                    ffree(failed_target);
                } 
            }

            if (packet.result == -2) { //He recibido un NACk

                pthread_mutex_lock(&realm->maester.envoy_mutex);
                if (id >= 0) {
                    realm->maester.envoys[id].ocupat = 0;
                    realm->maester.envoys[id].mission_type = 0;
                }
                    pthread_mutex_unlock(&realm->maester.envoy_mutex);
            }
            
            // Per si es mor un envoy.
            if (packet.result == 777) {
                pthread_mutex_lock(&realm->maester.envoy_mutex);
                if (id >= 0) {
                    realm->maester.envoys[id].ocupat = 2; 
                    realm->maester.envoys[id].mission_type = 0;
                    pthread_mutex_unlock(&realm->maester.envoy_mutex);
                    char* buffer;
                    asprintf(&buffer, "\n>>> Envoy #%d has disapeared.\n$ ", id);
                    printFile(1, buffer);
                    ffree(buffer);
                }
            }
        }
    }
    return NULL;
}

void killEnvoys(Realm* realm) {
    for (int i = 0; i < realm->maester.num_envoys; i++) {
        if (realm->maester.envoys[i].fd_to_fill > 0) {
            close(realm->maester.envoys[i].fd_to_fill);
            kill(realm->maester.envoys[i].pid, SIGTERM);
            waitpid(realm->maester.envoys[i].pid, NULL, 0);
        }
    }
}

void manageEnvoy(int envoy_id, int fd_read, int fd_write, Realm* realm_pointer, semaphore* envoy_sem) {
    Realm realm = *realm_pointer;
    char* buffer;
    MissionPacket packet;
    int final_result = 0;

    g_envoy_id = envoy_id;
    g_fd_write_pipe = fd_write;


    while (!quit) {
        SEM_wait(envoy_sem);

        if (quit) {
            break;
        }
        
        ssize_t bytes = read(fd_read, &packet, sizeof(MissionPacket));

        if (bytes > 0) {
            Route dest_route;
            dest_route.ip = packet.ip;
            dest_route.port = packet.port;
            dest_route.kingdom = packet.realm_target;

            int rv;

            fd_set set;
            struct timeval timeout;

            switch (packet.mission_type) {
                case 1: 
                    MissionPacket mid_pledge_packet;

                    int res_pledge = pledgeRealm(&realm, packet.realm_target, packet.extra_data, dest_route);
                    if (res_pledge == -1) {
                        final_result = -1;
                        break;
                    }

                    memset(&mid_pledge_packet, 0, sizeof(MissionPacket));
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);

                    if (rv == -1) {
                        //print("Select error\n");
                        final_result = -1;
                        break;    
                    } else if (rv == 0) {
                        char* display_name = NULL;
                        setDefaultKingdomName(packet.realm_target, &display_name);
                        asprintf(&buffer, "\n>>> Pledge could not reach %s.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(packet.realm_target);
                        final_result = -1;
                        break;
                    } else if (rv > 0) {
                        int bytes_read = read(fd_read, &mid_pledge_packet, sizeof(MissionPacket));
                        if (bytes_read <= 0 || quit) {
                            final_result = -1;
                            break;
                        }
                        if (mid_pledge_packet.mission_type == CONTINUE_MISSION) {
                            final_result = 1; 
                        } else if (mid_pledge_packet.mission_type == ABORT_MISSION) {
                            final_result = -1; 
                            break; 
                        }
                    }
                    if (quit) {
                        final_result = -1;
                        break;
                    }
                    sendSigilFile(packet.realm_target, packet.extra_data, dest_route.ip, dest_route.port, &realm);

                    // Esperar fins ACK32
                    memset(&mid_pledge_packet, 0, sizeof(MissionPacket));
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);
                    if (rv == -1) {
                        //print("Select error\n");
                        final_result = -1;
                        break;
                    } else if (rv == 0) {
                        char* display_name = NULL;
                        setDefaultKingdomName(packet.realm_target, &display_name);
                        asprintf(&buffer, "\n>>> Pledge ACK32 has not been received from %s.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(packet.realm_target);
                        final_result = -1;
                        break;
                    } else if (rv > 0) {
                        int bytes_read = read(fd_read, &mid_pledge_packet, sizeof(MissionPacket));
                        if (bytes_read <= 0 || quit) {
                            final_result = -1;
                            break;
                        }
                        if (mid_pledge_packet.mission_type == ABORT_MISSION) {
                            final_result = -1;
                            break;
                        }
                    }

                    // Esperar fins pledge respond
                    memset(&mid_pledge_packet, 0, sizeof(MissionPacket));
                    timeout.tv_sec = TIMEOUT;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);

                    if (rv == -1) {
                        //print("Select error\n");
                        final_result = -1;
                        break;
                    } else if (rv == 0) {
                        char* display_name = NULL;
                        setDefaultKingdomName(packet.realm_target, &display_name);
                        asprintf(&buffer, "\n>>> Pledge to %s has failed (TIMEOUT).\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(packet.realm_target);
                        final_result = -1;
                        break;
                    } else if (rv > 0) {
                        int bytes_read = read(fd_read, &mid_pledge_packet, sizeof(MissionPacket));
                        if (bytes_read <= 0 || quit) {
                            final_result = -1;
                            break;
                        }
                        if (mid_pledge_packet.mission_type == CONTINUE_MISSION) {
                            // enviar ack 0x31
                            sendAckPledge(&realm, mid_pledge_packet.extra_data);
                            //print("S'ha rebut respota de pledge\n");
                            final_result = 1;
                        }
                    }
                    break;

                case 2: 
                    //trade
                    // Esperar fins ACK
                    MissionPacket midMissionTrade; 
                    
                    memset(&midMissionTrade, 0, sizeof(MissionPacket));
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, NULL);

                    //ESPERANDO 0X31, confirmacion de que ha recibido header de la lista de la compra y va a empezar a recibir el fichero                  
                    if (rv > 0) {
                        read(fd_read, &midMissionTrade, sizeof(MissionPacket)); 
                        if (midMissionTrade.mission_type == CONTINUE_MISSION) {
                            final_result = 1; //todo bien
                        } else if (midMissionTrade.mission_type == ABORT_MISSION) {
                            final_result = -1; 
                            break;
                        } else if (midMissionTrade.mission_type == ALLY_NOT_AUTHENTICATED) {
                            char* display_name = NULL;
                            setDefaultKingdomName(packet.realm_target, &display_name);
                            asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", display_name);
                            printFile(1, buffer);
                            ffree(buffer); 
                            ffree(display_name);
                            final_result = -2;
                            break;
                        }
                    } else if (rv == 0) {  //timeout
                        final_result = -1;    
                        break;                 
                    } else {
                        //error en el select
                        final_result = -1; 
                        break; 
                    }

                    char* list_txt; 
                    char* realm_lower = malloc(strlen(packet.realm_target) + 1);
                    strcpy(realm_lower, packet.realm_target);
                    toLowerCase(realm_lower);
                    asprintf(&list_txt, "%s/%sfrom%s_desiredlist.txt", realm.maester.user_dir, realm_lower, realm.maester.user_dir);
                    ffree(realm_lower);

                    //SendshoppingList devuelve un -1 si hay error (no puede abrir fichero, no puede connectarse al socker, error interno de lectura)
                    if (sendShoppingList(packet.realm_target, dest_route.ip, dest_route.port, list_txt, &realm) == -1) {
                        print("ERROR: Failed to send shopping list (file access problem or network problem).");
                        final_result = -1; 
                        ffree(list_txt);
                        break;
                    } 

                    char* display_target = NULL;
                    setDefaultKingdomName(packet.realm_target, &display_target);
                    // char* buffer_sent;
                    // asprintf(&buffer_sent, "Trade list has been dispatched to %s.\n", display_target);
                    // printFile(1, buffer_sent);
                    // ffree(buffer_sent);
                    ffree(display_target);

                    memset(&midMissionTrade, 0, sizeof(MissionPacket)); 
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);
                    
                    // Esperar a recibir el resultado del ACK 0x32 (OK/KO del md5sum) por el pipeline
                    if (rv > 0) {
                        read(fd_read, &midMissionTrade, sizeof(MissionPacket)); 
                        if (midMissionTrade.mission_type == CONTINUE_MISSION) { //resultado de 0x32: md5sum OK
                            final_result = 1; 
                        } else if (midMissionTrade.mission_type == ABORT_MISSION) {
                            print("ERROR: Failed to send shopping list (MD5SUM error notified)");
                            final_result = -1; 
                            break; 
                        }
                    } else if (rv == 0) {
                        //timeout
                        final_result = -1;
                        break; 
                    } else {
                        //error en el select
                        final_result = -1;
                        break; 
                    }

                    // Esperar a recibir el resulado deL TRADE 0x16 por el pipeline
                    memset(&midMissionTrade, 0, sizeof(MissionPacket)); 
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);

                    if (rv > 0) {
                        read(fd_read, &midMissionTrade, sizeof(MissionPacket)); 
                        if (midMissionTrade.mission_type == TRADE_VALIDATION_OK) {
                            
                            char* display_target2 = NULL;
                            setDefaultKingdomName(packet.realm_target, &display_target2);
                            char* buffer_accepted;
                            asprintf(&buffer_accepted, "\n>>> Order accepted by %s. Stock updated.\n$ ", display_target2);
                            printFile(1, buffer_accepted);
                            ffree(buffer_accepted);
                            ffree(display_target2);

                            processShoppingList_ADD(&realm, list_txt, packet.realm_target);
                        } else if (midMissionTrade.mission_type == TRADE_VALIDATION_PRODUCT_NOT_FOUND) {
                            print("\n>>> Some products do not exist. Act shopping list with list products.\n$ "); 
                        } else if (midMissionTrade.mission_type == TRADE_VALIDATION_NOT_ENOUGH) {
                            print("\n>>> There's no sufficient products. Act shopping list with list products.\n$ "); 
                        }
                        final_result = 1; 
                    } else if (rv == 0) {
                        //timeout
                        final_result = -1;
                        break; 
                    } else {
                        //error en el select
                        final_result = -1;
                        break; 
                    }

                    ffree(list_txt);
                    break;
                
                case 3: //List products
                    MissionPacket mid_list_packet; 
                    
                    int res_list = listProductsFromAlly(&realm, packet.realm_target, dest_route);
                    if (res_list == -1) {
                        final_result = -1;
                        break;
                    }

                    // Esperar fins Rebre 0x12 (ack fitxer) o 0x15 (no authenticated)
                    memset(&mid_list_packet, 0, sizeof(MissionPacket));
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);

                    if (rv == -1) { //Error select
                        //print("Select error\n");
                        final_result = -1;
                        break; 
                    } else if (rv == 0) { //Timeout select
                        char* display_name = NULL;
                        setDefaultKingdomName(packet.realm_target, &display_name);
                        asprintf(&buffer, "\n>>> List products could not reach %s.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(packet.realm_target);
                        final_result = -1;
                        break;
                    } else { //Paquet mission_type rebut
                        read(fd_read, &mid_list_packet, sizeof(MissionPacket));
                        if (mid_list_packet.mission_type == ALLY_NOT_AUTHENTICATED) {
                            char* display_name = NULL;
                            setDefaultKingdomName(packet.realm_target, &display_name);
                            asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", display_name);
                            printFile(1, buffer);
                            ffree(buffer); 
                            ffree(display_name);
                            final_result = -2;
                            break;
                        } else if (mid_list_packet.mission_type == CONTINUE_MISSION) {
                            sendAckPledge(&realm, mid_list_packet.extra_data);
                        } else if (mid_list_packet.mission_type == ABORT_MISSION) {
                            final_result = -1; 
                            break; 
                        }
                    }              

                    // Esperar fins Rebre 0x13
                    memset(&mid_list_packet, 0, sizeof(MissionPacket));
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&set);
                    FD_SET(fd_read, &set);
                    rv = select(fd_read + 1, &set, NULL, NULL, &timeout);

                    if (rv == -1) { //Error en el select
                        //print("Select error\n");
                        final_result = -1;
                        break;
                    } else if (rv == 0) { //Timeout select
                        char* display_name = NULL;
                        setDefaultKingdomName(packet.realm_target, &display_name);
                        asprintf(&buffer, "\n>>>2 List products could not reach %s.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(packet.realm_target);
                        final_result = -1;
                        break;
                    } else if (rv > 0){
                        read(fd_read, &mid_list_packet, sizeof(MissionPacket));

                        if (mid_list_packet.mission_type == LIST_PRODUCTS_OK) {
                            char* stockPath = NULL; 
                            char* realm_lower = malloc(strlen(packet.realm_target) + 1);
                            strcpy(realm_lower, packet.realm_target);
                            toLowerCase(realm_lower);
                            asprintf(&stockPath, "%s/%s_stock.db", realm.maester.user_dir, realm_lower);
                            printListProducts(stockPath, packet.realm_target);
                            ffree(realm_lower);
                            ffree(stockPath);
                            
                            sendAck32Pledge(&realm, 1, mid_list_packet.extra_data);
                            final_result = 1;
                        } else if (mid_list_packet.mission_type == LIST_PRODUCTS_KO) {
                            sendAck32Pledge(&realm, 0, mid_list_packet.extra_data);
                            final_result = -1;
                        }
                    }
                    break;

                default:
                    break;
            }
            
            ResponsePacket response;
            response.envoy_id = envoy_id;
            response.result = final_result;

            write(fd_write, &response, sizeof(ResponsePacket));
            // asprintf(&buffer, "Envoy %d: Misió completada!\n", envoy_id);
            // printFile(1, buffer);
            // ffree(buffer);
        }
    }
    close(fd_read);
    close(fd_write);

    realm_pointer->inventory = realm.inventory;

    freeRealmEnvoy(realm_pointer);
}

void initEnvoys(Realm* realm) {
    int pipe_global[2];

    if (pipe(pipe_global) < 0){
        print("Error creating pipe\n");
        return;
    }
    
/*
fd_read lo usa el padre en envoyListenerThread() para leer los ResponsePacket que manden los hijos.
fd_write lo heredan los hijos tras el fork(), y cada hijo lo usa para escribir su ResponsePacket cuando termina la misión.
*/
    realm->maester.fd_read = pipe_global[0];
    realm->maester.fd_write = pipe_global[1];

    for (int i = 0; i < realm->maester.num_envoys; i++) {
        SEM_constructor(&realm->maester.envoy_mission_sems[i]);
        SEM_init(&realm->maester.envoy_mission_sems[i], 0);
        int pipe_pare_to_fill[2]; 
        if (pipe(pipe_pare_to_fill) < 0){
            print("Error creating pipe\n");
            return;
        }

        pid_t pid = fork();
        if (pid < 0) {
            print("Error creating fork\n");
            exit(1);
        }
        if (pid == 0) {
            close(pipe_pare_to_fill[1]);
            close(realm->maester.fd_read);
            manageEnvoy(i, pipe_pare_to_fill[0], realm->maester.fd_write, realm, &realm->maester.envoy_mission_sems[i]);
            exit(0);
        } else {
            close(pipe_pare_to_fill[0]);
            realm->maester.envoys[i].pid = pid;
            realm->maester.envoys[i].fd_to_fill = pipe_pare_to_fill[1];
            realm->maester.envoys[i].ocupat = 0;
        }
    }
    close(realm->maester.fd_write); 
}

void freeEnvoy(Realm* realm, int envoy_id) {
    pthread_mutex_lock(&realm->maester.envoy_mutex);
    realm->maester.envoys[envoy_id].ocupat = 0;
    realm->maester.envoys[envoy_id].mission_type = 0;
    pthread_mutex_unlock(&realm->maester.envoy_mutex);
}

//Notifica mediante el paquete MissionPaquet del resultado de alguna accion al envoy.
void notifyMidMissionEnvoyResult(Realm* realm, int envoy_id, int result_id) {
    MissionPacket packet; 
    memset(&packet, 0, sizeof(MissionPacket)); 

    packet.mission_type = result_id; 

    write(realm->maester.envoys[envoy_id].fd_to_fill, &packet, sizeof(MissionPacket));
}

//Para que continue la mision, he recibido el ack ya por ejemplo.
void continueEnvoyMission(Realm* realm, int envoy_id) {
    notifyMidMissionEnvoyResult(realm, envoy_id, CONTINUE_MISSION);
}

//Para que aborte la mision por ejemplo, no he detectado el fichero de la lista de la compra.
void abortEnvoyMission(Realm* realm, int envoy_id) {
    notifyMidMissionEnvoyResult(realm, envoy_id, ABORT_MISSION);
}







