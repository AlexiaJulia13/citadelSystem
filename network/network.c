#define _GNU_SOURCE
#include "network.h"

Route getDefault(Realm* realm){
    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (strcmp(realm->maester.routes[i].kingdom, "DEFAULT") == 0) {
            return realm->maester.routes[i];
        }
    }
    Route error_route;
    error_route.kingdom = NULL;
    error_route.ip = NULL;
    error_route.port = NULL;
    error_route.aliat = 0;
    return error_route; //retorna null si no ha trobat una default
}

Route findRoute(Realm* realm, char* realm_name){
    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (strcmp(realm->maester.routes[i].kingdom, upper_realm_name) == 0 && realm->maester.routes[i].port[0] != '0') {
            free(upper_realm_name);
            return realm->maester.routes[i];
        }
    }
    
    free(upper_realm_name);
    return getDefault(realm);
}

// void showTrama(Trama trama_rebuda, int fd_client, int envia) {
//     if (envia) {
//         printf("DEBUG ENVIA-");
//     } else {
//         printf("DEBUG REB-"); 
//     }
//     printf("Trama: (fd: %d): Type: 0x%02X, Origin: %.20s, Dest: %.20s, Data length: %d, Data: %.255s, Checksum: %d\n",
//             fd_client,
//             trama_rebuda.type,
//             trama_rebuda.origin,
//             trama_rebuda.dest_kingdom,
//             (trama_rebuda.data_length[0] << 8) | trama_rebuda.data_length[1],
//             trama_rebuda.data,
//             (trama_rebuda.checksum[0] << 8) | trama_rebuda.checksum[1]
//     );
    
// }

void makeAliat(Realm* realm, char* realm_dest, Route dest_route){
    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (strcmp(realm->maester.routes[i].kingdom, realm_dest) == 0) {
            free(realm->maester.routes[i].ip);
            free(realm->maester.routes[i].port);

            realm->maester.routes[i].aliat = 1;
            realm->maester.routes[i].ip = malloc(strlen(dest_route.ip) + 1);
            strcpy(realm->maester.routes[i].ip, dest_route.ip);
            realm->maester.routes[i].port = malloc(strlen(dest_route.port) + 1);
            strcpy(realm->maester.routes[i].port, dest_route.port);
            break;
        }
    }
}

void makeNoAliat(Realm* realm, char* realm_dest){
    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (strcmp(realm->maester.routes[i].kingdom, realm_dest) == 0) {
            realm->maester.routes[i].aliat = -1;
        }
    }
}

int openClientConn(char *ip, int port) {
    struct sockaddr_in s_addr;
    int fd_socket = -1;

    fd_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    
    if (fd_socket < 0) {
        print("Error with port vinculation\n");
        return ERR_CODE_SOCKET;
    }

    memset(&s_addr, 0, sizeof(s_addr));
    s_addr.sin_family = AF_INET;
    s_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &s_addr.sin_addr) < 0) {
        print(ERR_CONV_IP);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    if (connect(fd_socket, (struct sockaddr *)&s_addr, sizeof(s_addr)) < 0) {
        print(ERR_BIND);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    return fd_socket;
}

int openListenConn(char* ip, int port) {
    struct sockaddr_in s_addr;
    int fd_socket = -1;

    fd_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (fd_socket < 0) {
        print(ERR_SOCKET);
        return ERR_CODE_SOCKET;
    }

    memset(&s_addr, 0, sizeof(s_addr));
    s_addr.sin_family = AF_INET;
    s_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &s_addr.sin_addr) < 0) {
        print(ERR_CONV_IP);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    if (bind(fd_socket, (void *) &s_addr, sizeof(s_addr)) < 0) {
        print(ERR_BIND);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    listen(fd_socket, MAX_CONN);

    return fd_socket;
}

void copy_until_dollar(char* dest, char* src, int max_len) {
    int i = 0;

    while (i < max_len && src[i] != '$') {
        dest[i] = src[i];
        i++;
    }

    dest[i] = '\0';  
}

Trama fillTrama(char* buffer) {
    Trama trama;

    trama.type = buffer[0];

    copy_until_dollar(trama.origin, buffer + 1, 20);

    copy_until_dollar(trama.dest_kingdom, buffer + 21, 20);
    toUpper(trama.dest_kingdom);

    trama.data_length[0] = buffer[41];
    trama.data_length[1] = buffer[42];

    copy_until_dollar(trama.data, buffer + 43, DATA_SIZE);

    trama.checksum[0] = buffer[318];
    trama.checksum[1] = buffer[319];

    return trama;
}

int checkChecksum(char* buffer) {
    int checksum = 0;

    for (int i = 0; i < 318; i++) {
        checksum += (unsigned char)buffer[i];  // ← AFEGEIX AIXÒ
    }

    checksum %= 65536;

    int received = ((unsigned char)buffer[318] << 8) | (unsigned char)buffer[319];
    //printf("checksum c:%d, r:%d\n", checksum, received);
    return checksum == received;
}

void calcularChecksum(Trama* trama) {
    int checksum = 0;

    checksum += (unsigned char)trama->type;  

    for (int  i = 0; i < ORIGIN_SIZE; i++) {
        checksum += (unsigned char)trama->origin[i];  
    }

    for (int  i = 0; i < KINGDOM_SIZE; i++) {
        checksum += (unsigned char)trama->dest_kingdom[i];  
    }

    for (size_t  i = 0; i < 2; i++) {
        checksum += (unsigned char)trama->data_length[i];  
    }

    for (size_t  i = 0; i < DATA_SIZE; i++) {
        checksum += (unsigned char)trama->data[i];  
    }

    checksum %= 65536;

    trama->checksum[0] = (checksum >> 8) & 0xFF;
    trama->checksum[1] = checksum & 0xFF;
}

//TODO: borrar!!
/*
int checkTramaChecksum(Trama trama) {
    int original_checksum = (trama.checksum[0] << 8) | trama.checksum[1];
    calcularChecksum(&trama);
    return (trama.checksum[0] << 8 | trama.checksum[1]) == original_checksum;
} */

int iAmDestination(Trama trama, Maester* maester){
    if (strcmp(trama.dest_kingdom, maester->kingdom) == 0 || trama.type == 0x25) {
        return 1;
    }
    return 0;
}

int findRouteIndex(Maester* maester, char* ip_port) {
    int index = -1;
    char* ip = NULL;
    char* port = NULL;
    parseRoute(ip_port, &ip, &port);
    for (int i = 0; i < maester->num_routes; i++) {
        if (strcmp(maester->routes[i].ip, ip) == 0 && strcmp(maester->routes[i].port, port) == 0) {
            if (strcmp(maester->routes[i].kingdom, "DEFAULT") != 0) {
                index = i;
                break;
            }
        }
    }
    ffree(ip);
    ffree(port);
    return index; 
}

void parseRoute(char* origin, char** ip_origin, char** port_origin) {
    int found_separator = 0, ip_length = 1, port_length = 1, error = 0; 

    char* temp = NULL; 
    char character; 

    *ip_origin = (char*)malloc(1*sizeof(char));
    *port_origin = (char*)malloc(1*sizeof(char)); 
    
    if (*ip_origin == NULL || *port_origin == NULL) {
        print("Error al fer malloc\n");
        error = 1;  
    } else {
        for (int i = 0; origin[i] != '\0'; i++) {
            character = origin[i];
            if (character == ':') {
                found_separator = 1; 
            } else {
                if (!found_separator) {
                    ip_length++;
                    temp = realloc(*ip_origin, (ip_length) * sizeof(char)); 
                    if (temp == NULL) {
                        error = 1; 
                    } else {
                        *ip_origin = temp;
                        (*ip_origin)[ip_length - 2] = character; 
                        (*ip_origin)[ip_length - 1] = '\0';
                    }
                } else {
                    port_length++;
                    temp = realloc(*port_origin, (port_length) * sizeof(char)); 
                    if (temp == NULL) {
                        error = 1; 
                    } else {
                        *port_origin = temp;
                        (*port_origin)[port_length - 2] = character; 
                        (*port_origin)[port_length - 1] = '\0';
                    }
                }
            }
        }
    }

    if (error) {
        free(*ip_origin);
        free(*port_origin);
        *ip_origin = NULL; 
        *port_origin = NULL; 
    }
}


void getSigilName(char* realm_name, char** sigilPath) {
    toLowerCase(realm_name);
    asprintf(sigilPath, "%s.png", realm_name);    
}

//devuleve -1 si ha habido un error
//devuelve 0 si no ha habido ningun error
int sendShoppingList(char* dest_kingdom, char* ip, char* port_str, char* list_path, Realm* realm) {
    toLowerCase(list_path);
    int fd_file = open(list_path, O_RDONLY);

    if (fd_file < 0) {
        print("Error opening shoppingList file\n");
        return -1;
    }

    int port = atoi(port_str);
    //TODO: Comprovar que ip i port son validos por si aca
    
    // char* buffer2;
    // asprintf(&buffer2, "%s-%s\n", ip, port_str);
    // printFile(1, buffer2);
    // ffree(buffer2);

    int fd_socket = openClientConn(ip, port);
    
    if (fd_socket < 0) {
        print("Error opening client connection for shopping list transmission.\n"); 
        close(fd_file);
        return -1; 
    }
    
    char buffer[DATA_SIZE];
    int bytes_read = 0;
    memset(buffer, 0, DATA_SIZE); 
    bytes_read = read(fd_file, buffer, DATA_SIZE);

    while (bytes_read > 0) {
        Trama trama_shoppingList = buildTrama0x15(realm, dest_kingdom, buffer, bytes_read);
        calcularChecksum(&trama_shoppingList);
        
        write_all(fd_socket, &trama_shoppingList);

        memset(buffer, 0, DATA_SIZE); 
        bytes_read = read(fd_file, buffer, DATA_SIZE);
        usleep(50000);
    }

    if (bytes_read < 0) {
        print("Error reading file\n");
        close(fd_socket);
        close(fd_file);
        return -1;
    }
    
    close(fd_socket);
    close(fd_file);
    return 0;
}

void sendSigilFile(char* dest_kingdom, char* img_path, char* ip, char* port_srt, Realm* realm) {
    int fd_file = open(img_path, O_RDONLY);
    if (fd_file < 0) {
        print("Error opening sigil file\n");
        return;
    }

    int port = atoi(port_srt);

    //TODO: Comprovar que ip i port son validos por si aca
    int fd_socket = openClientConn(ip, port);
    
    if (fd_socket < 0) {
        print("Error connecting for sigil transfer\n"); 
        close(fd_file);
        return; 
    }
    
    char buffer[DATA_SIZE];
    int bytes_read = 0;
    memset(buffer, 0, DATA_SIZE); 
    bytes_read = read(fd_file, buffer, DATA_SIZE);

    while (bytes_read > 0) {
        Trama trama_sigil = buildTrama0x02(realm, dest_kingdom, buffer, bytes_read);
        calcularChecksum(&trama_sigil);
        
        write_all(fd_socket, &trama_sigil);

        memset(buffer, 0, DATA_SIZE); 
        bytes_read = read(fd_file, buffer, DATA_SIZE);
        usleep(50000);
    }
    
    if (bytes_read < 0) {
        print("Error reading file\n");
    }
    
    close(fd_socket);
    close(fd_file);
}


void sendStockFile(Realm* realm, char* dest_kingdom, char* stock_filepath) {
    int fd_file = open(stock_filepath, O_RDONLY);
    if (fd_file < 0) {
        print("Error opening stock file\n");
        return;
    }

    Route dest_route = findRoute(realm, dest_kingdom);
    int port = atoi(dest_route.port);

    int fd_socket = openClientConn(dest_route.ip, port);
    if (fd_socket < 0) {
        print("Error connecting for stock file transfer\n");
        close(fd_file);
        return;
    }

    char buffer[DATA_SIZE];
    int bytes_read;
    memset(buffer, 0, DATA_SIZE);
    bytes_read = read(fd_file, buffer, DATA_SIZE);

    while (bytes_read > 0) {
        Trama trama_stock = buildTrama0x13(realm, buffer, bytes_read, dest_kingdom);
        calcularChecksum(&trama_stock);

        //showTrama(trama_stock, 0);
        write_all(fd_socket, &trama_stock);

        memset(buffer, 0, DATA_SIZE);
        bytes_read = read(fd_file, buffer, DATA_SIZE);

        usleep(10000);
    }

    if (bytes_read < 0) {
        print("Error reading stock file\n");
    }

    close(fd_socket);
    close(fd_file);
}


char* extractBinData(char* buffer, int data_length) {
    if (data_length <= 0) return NULL;
    char* data = malloc(data_length);

    if (data == NULL) {
        return NULL; 
    }

    for (int i = 0; i < data_length; i++) {
        data[i] = buffer[43 + i]; 
    }
    return data;
}


int findProductsEnvoy(Realm* realm) {
    pthread_mutex_lock(&realm->maester.envoy_mutex);
    for (int i = 0; i < realm->maester.num_envoys; i++) {
        if (realm->maester.envoys[i].ocupat == 1 && realm->maester.envoys[i].mission_type == 3) {
            pthread_mutex_unlock(&realm->maester.envoy_mutex);
            return i;
        }
    }
    pthread_mutex_unlock(&realm->maester.envoy_mutex);
    return 0;
}

int getEnvoyID(int mission, char* realm_name, Realm* realm) {
    int indx = -1; 
    
    if (realm_name == NULL) {
        return indx; 
    }
    
    pthread_mutex_lock(&realm->maester.envoy_mutex); 

    for (int i = 0; i < realm->maester.num_envoys; i++) {
        Envoy* envoy = &realm->maester.envoys[i];

        if (envoy->ocupat == 1) {
            if (envoy->mission_type == mission && strcmp(envoy->realm_target, realm_name) == 0) {
                indx = i;
                break;
            }
        }
    }
    
    pthread_mutex_unlock(&realm->maester.envoy_mutex); 
    return indx; 
}

void sendAck32Pledge(Realm* realm, int accepted, char* ip_port) {
    Trama md5sum_ack;
    if (accepted) {
        md5sum_ack = buildTrama0x32(realm, 1);
    } else {
        md5sum_ack = buildTrama0x32(realm, 0);
    }
    Route route_back;
    parseRoute(ip_port, &route_back.ip, &route_back.port);
    int res = sendTramaAsClient(route_back, &md5sum_ack);
    ffree(route_back.ip);
    ffree(route_back.port);
    if (res != 0) {
        print("CONNECTION ERROR: Something happened trying to send ack\n");
    }
}

//cambiar trama rebuda por buffer!!
void processTramaAsDestination(Trama trama_rebuda, char* received_buffer, Realm* realm) {
    char* buffer = NULL;
    char* display_name = NULL; 
    int pos;
    char* stock_filepath;
    int data_len;
    int idx;
    int envoy_idx;
    
    switch (trama_rebuda.type) {
        case 0x01: //he rebut pledge realm
            //Notifico que m'ha arribat un pledge
            char* realm_origin = NULL; 
            char* sigil_name = NULL;
            char* file_size = NULL;
            char* md5sum = NULL; 
            
            pos = 0;
            pos = readUntil(trama_rebuda.data, '&', &realm_origin, pos);
            pos = readUntil(trama_rebuda.data, '&', &sigil_name, pos);
            pos = readUntil(trama_rebuda.data, '&', &file_size, pos);
            pos = readUntil(trama_rebuda.data, '$', &md5sum, pos);

            setDefaultKingdomName(realm_origin, &display_name);
            asprintf(&buffer, "\n>>> Alliance request received from %s.\n$ ", display_name);
            printFile(1, buffer);
            ffree(buffer);
            toUpper(realm_origin);

            sendAckPledge(realm, trama_rebuda.origin);
            addPendingPledge(&(realm->maester), realm_origin, sigil_name, file_size, md5sum, trama_rebuda.origin);
            
            ffree(realm_origin);
            ffree(display_name);
            ffree(sigil_name);
            ffree(file_size);
            ffree(md5sum);
            break;
        case 0x02:
            data_len =  ((unsigned char)trama_rebuda.data_length[0] << 8) | (unsigned char)trama_rebuda.data_length[1];
            
            pthread_mutex_lock(&realm->maester.pledge_mutex);
            idx = findPendingPledgeIndex(&realm->maester, trama_rebuda.origin);
            if (idx < 0) {
                break;
            }

            char* sigilPath = NULL;
            asprintf(&sigilPath, "%s/%s_sigil.png", realm->maester.user_dir, realm->maester.pending_pledges[idx].sigil_name);
            
            if (realm->maester.pending_pledges[idx].current_fileSize == 0) {
                int fd_reset = open(sigilPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                close(fd_reset);
            }

            int fd = open(sigilPath, O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd >= 0) {
                char* bin_data = extractBinData(received_buffer, data_len);
                if (bin_data != NULL) {
                    write(fd, bin_data, data_len); //escric directament el buffer rebut
                    free(bin_data);
                } 
                close(fd);

                realm->maester.pending_pledges[idx].current_fileSize += data_len;
                if (realm->maester.pending_pledges[idx].current_fileSize >= realm->maester.pending_pledges[idx].fileSize) {
                    char* calculated_md5 = NULL;

                    //print("le rebut tot\n");

                    asprintf(&buffer, "\n>SIGIL PATH EN EL Q FAIG Md5sum = %s\n$ ", sigilPath);
                    //printFile(1, buffer); 
                    ffree(buffer);

                    if (getMd5sum(sigilPath, &calculated_md5) == 0) {
                        Trama md5sum_ack;
                        
                        if (strcmp(calculated_md5, realm->maester.pending_pledges[idx].md5sum) == 0) {
                            md5sum_ack = buildTrama0x32(realm, 1); 
                            realm->maester.pending_pledges[idx].current_fileSize = 0;
                        } else {
                            md5sum_ack = buildTrama0x32(realm, 0);
                            removePendingPledgeByIP(&realm->maester, trama_rebuda.origin);
                        }

                        Route route_back;
                        parseRoute(trama_rebuda.origin, &route_back.ip, &route_back.port);
                        
                        asprintf(&buffer, "\n>>> IP TORNADA ACK MD5SUM es %s, %s\n$ ", route_back.ip, route_back.port);
                        //printFile(1, buffer); 
                        ffree(buffer);

                        int res = sendTramaAsClient(route_back, &md5sum_ack);
                        ffree(route_back.ip);
                        ffree(route_back.port);
                        
                        if (res != 0) {
                            print("CONNECTION ERROR: Something happened trying to send ack\n$");
                        }
                    }

                    ffree(calculated_md5);
                }                    
            }
            pthread_mutex_unlock(&realm->maester.pledge_mutex);
            ffree(sigilPath);
            break;

        case 0x03: //he rebut pledge response ACCEPT/REJECT
            //De moment, només es pot tenir un pledge realm actiu.
            //TODO: editar timeout passed per a que funcioni amb múltiples pledges  
            char* response = NULL;  
            char* realm_responding = NULL; 

            pos = 0; 
            pos = readUntil(trama_rebuda.data, '&', &response, pos);
            readUntil(trama_rebuda.data, '$', &realm_responding, pos); 
            
            Route route_desti;
            parseRoute(trama_rebuda.origin, &route_desti.ip, &route_desti.port);
            int envoy_addressing_pledge = getEnvoyID(1, realm_responding, realm); 
            
            if (envoy_addressing_pledge == -1) {
                sendNack(trama_rebuda.origin, realm->maester.kingdom); 
            } else {
                if (strcmp(response, "ACCEPT") == 0) {
                    //Fer aliat a qui m'ha respost
                    makeAliat(realm, realm_responding, route_desti);    

                    //Mostrar missatge Nova Aliança
                    setDefaultKingdomName(realm_responding, &display_name);
                    asprintf(&buffer, "\n>>> Alliance with %s forged successfully!\n$ ", display_name);
                    printFile(1, buffer); 
                    ffree(buffer);
                    ffree(display_name);

                    acceptRequestedPledge(&realm->maester, realm_responding);
                } else if (strcmp(response, "REJECT") == 0) {
                    //Mostrar missatge Rejected Alliance
                    makeNoAliat(realm, realm_responding);

                    setDefaultKingdomName(realm_responding, &display_name);
                    asprintf(&buffer, "\n>>> Alliance with %s was refused!\n$ ", display_name);
                    printFile(1, buffer);
                    ffree(buffer);
                    ffree(display_name);
                    
                    denyRequestedPledge(&realm->maester, realm_responding); 
                }
                //wakeUpEnvoy(realm, realm_responding);
                
                MissionPacket respond;
                memset(&respond, 0, sizeof(MissionPacket));
                respond.mission_type = CONTINUE_MISSION;
                strcpy(respond.extra_data, trama_rebuda.origin);
                write(realm->maester.envoys[envoy_addressing_pledge].fd_to_fill, &respond, sizeof(MissionPacket));
                //pipe necessita trsms            
            }
            ffree(route_desti.port); 
            ffree(route_desti.ip); 
            ffree(realm_responding);
            ffree(response);
            break;

        case 0x11:
            Route route_back;
            parseRoute(trama_rebuda.origin, &route_back.ip, &route_back.port);

            setDefaultKingdomName(trama_rebuda.data, &display_name);
            asprintf(&buffer, "\n>>> LIST PRODUCTS request from %s.\nUnveiling the vault of goods…\nThe list has been sealed and sent forth.\n", display_name);
            printFile(1, buffer);
            ffree(buffer);
            ffree(display_name);

            int ally = alreadyAlly(trama_rebuda.data, &realm->maester);
            if (ally) {
                //preparacion 0x12
                char* md5sum = NULL;
                char* filename_stock = NULL; 
                asprintf(&filename_stock, "%s_stock.db", realm->maester.user_dir);
                if (getMd5sum(filename_stock, &md5sum) == -1) {
                    print("Error in md5sum\n");
                    return;
                }

                long filesize = getFilesize(filename_stock);
                if (filesize == -1) {
                    print("Error in filesize\n");
                    free(md5sum);
                    return;
                }

                Trama trama_pledge = buildTrama0x12(realm, trama_rebuda.data, filename_stock, filesize, md5sum);
                int res = sendTramaAsClient(route_back, &trama_pledge);
                
                ffree(md5sum);
                ffree(filename_stock);
                
                if (res != 0) {
                    print("CONNECTION ERROR: Something happened trying to send stock file\n");
                }
            } else {
                print(">> But it's not ally.. Sending warning!\n");
                Trama trama_auth = buildTrama0x25(realm, trama_rebuda.data);
                int res = sendTramaAsClient(route_back, &trama_auth);
                if (res != 0) {
                    print("CONNECTION ERROR: Something happened trying to send warning\n");
                }
            }

            print("$ ");

            ffree(route_back.ip); 
            ffree(route_back.port); 
            break;

        case 0x12:
            char* filename_0x12 = NULL;
            char* file_size_0x12 = NULL; 
            char* md5sum_0x12 = NULL;

            pos = 0;
            pos = readUntil(trama_rebuda.data, '&', &filename_0x12, pos);
            pos = readUntil(trama_rebuda.data, '&', &file_size_0x12, pos);
            pos = readUntil(trama_rebuda.data, '$', &md5sum_0x12, pos);

            int route_idx = findRouteIndex(&realm->maester, trama_rebuda.origin);

            envoy_idx = getEnvoyID(3, realm->maester.routes[route_idx].kingdom, realm);
            addStockListInfo(&realm->maester, envoy_idx, filename_0x12, md5sum_0x12, file_size_0x12);

            asprintf(&stock_filepath, "%s/%s", realm->maester.user_dir, filename_0x12);
             
            //si ja existeix el fitxer s'esborrra
            //si no existeix el fitxer es crea un de nou
            int fd_stock = open(stock_filepath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd_stock < 0){
                perror(stock_filepath);
                print("Error creating the stock file!!\n");
            }
            close(fd_stock);
            
            ffree(stock_filepath);
            ffree(filename_0x12);
            ffree(file_size_0x12);
            ffree(md5sum_0x12);

            // pasar per la pipe el origin (ip:port)
            MissionPacket packet;
            memset(&packet, 0, sizeof(MissionPacket));
            packet.mission_type = CONTINUE_MISSION;
            strcpy(packet.extra_data, trama_rebuda.origin);
            write(realm->maester.envoys[envoy_idx].fd_to_fill, &packet, sizeof(MissionPacket));
            break;

        case 0x13:
        //estic rebent fitxer de la llista de la compra!
            int data_len_0x13 = ((unsigned char)trama_rebuda.data_length[0] << 8) |(unsigned char)trama_rebuda.data_length[1];
            char* stockPath_0x13 = NULL;
            int idx_0x13 = findRouteIndex(&realm->maester, trama_rebuda.origin);

            char* realm_name_lowercase_0x13 = malloc(strlen(realm->maester.routes[idx_0x13].kingdom) + 1);
            strcpy(realm_name_lowercase_0x13, realm->maester.routes[idx_0x13].kingdom);
            toLowerCase(realm_name_lowercase_0x13);

            asprintf(&stockPath_0x13, "%s/%s_stock.db", realm->maester.user_dir, realm_name_lowercase_0x13);
            ffree(realm_name_lowercase_0x13);

            pthread_mutex_lock(&realm->maester.pledge_mutex);
            int envoy_idx_0x13 = getEnvoyID(3, realm->maester.routes[idx_0x13].kingdom, realm);
            if (envoy_idx_0x13 == -1) {
                pthread_mutex_unlock(&realm->maester.pledge_mutex);
                ffree(stockPath_0x13);
                break;
            }
            PendingList* list_0x13 = realm->maester.envoys[envoy_idx_0x13].list_info;
            pthread_mutex_unlock(&realm->maester.pledge_mutex);

            pthread_mutex_lock(&realm->maester.pledge_mutex);
            if (list_0x13->current_fileSize == 0) {
                int fd_reset_0x13 = open(stockPath_0x13, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                close(fd_reset_0x13);
            }
            pthread_mutex_unlock(&realm->maester.pledge_mutex);

            int fd_list_0x13 = open(stockPath_0x13, O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd_list_0x13 >= 0) {
                char* bin_data = extractBinData(received_buffer, data_len_0x13);
                if (bin_data) {
                    write(fd_list_0x13, bin_data, data_len_0x13);
                    free(bin_data);
                }
                close(fd_list_0x13);

                pthread_mutex_lock(&realm->maester.pledge_mutex);
                list_0x13->current_fileSize += data_len_0x13;
                pthread_mutex_unlock(&realm->maester.pledge_mutex);

                if (list_0x13->current_fileSize >= list_0x13->fileSize) {
                    char* calculated_md5 = NULL;

                    if (getMd5sum(stockPath_0x13, &calculated_md5) == 0) {
                        if (strcmp(calculated_md5, list_0x13->md5sum) == 0) {
                            pthread_mutex_lock(&realm->maester.pledge_mutex);
                            list_0x13->current_fileSize = 0;
                            pthread_mutex_unlock(&realm->maester.pledge_mutex);

                            //comuniacio envoy
                            int envoy_idx_0x13 = getEnvoyID(3, realm->maester.routes[idx_0x13].kingdom, realm);
                            MissionPacket list_result_ok;
                            memset(&list_result_ok, 0, sizeof(MissionPacket));
                            list_result_ok.mission_type = LIST_PRODUCTS_OK;
                            strcpy(list_result_ok.extra_data, trama_rebuda.origin);
                            write(realm->maester.envoys[envoy_idx_0x13].fd_to_fill, &list_result_ok, sizeof(MissionPacket));

                            markListProductsDone(&realm->maester, realm->maester.routes[idx_0x13].kingdom);
                        } else {
                            pthread_mutex_lock(&realm->maester.pledge_mutex);
                            list_0x13->current_fileSize = 0;
                            pthread_mutex_unlock(&realm->maester.pledge_mutex);

                            //comunicacio envoy
                            int envoy_idx_0x13 = getEnvoyID(3, realm->maester.routes[idx_0x13].kingdom, realm);
                            MissionPacket list_result_ko;
                            memset(&list_result_ko, 0, sizeof(MissionPacket));
                            list_result_ko.mission_type = LIST_PRODUCTS_KO;
                            strcpy(list_result_ko.extra_data, trama_rebuda.origin);
                            write(realm->maester.envoys[envoy_idx_0x13].fd_to_fill, &list_result_ko, sizeof(MissionPacket));
                        }
                    }
                    ffree(calculated_md5);
                }
            }

            changeCmdStatus(realm); //s'ha acabat la missió
            ffree(stockPath_0x13);
            break;

        case 0x14: 
            //me habre de guardar el filename, filesize, md5sum
            
            char* filename_0x14 = NULL;
            char* file_size_0x14 = NULL; 
            char* md5sum_0x14 = NULL;

            pos = 0;
            pos = readUntil(trama_rebuda.data, '&', &filename_0x14, pos);
            pos = readUntil(trama_rebuda.data, '&', &file_size_0x14, pos);
            pos = readUntil(trama_rebuda.data, '$', &md5sum_0x14, pos);

            int route_index_0x14 = findRouteIndex(&realm->maester, trama_rebuda.origin);
            if (route_index_0x14 != -1) {
                setDefaultKingdomName(realm->maester.routes[route_index_0x14].kingdom, &display_name);
            
                asprintf(&buffer, "\n>>> Trade request received from %s.\n", display_name);
                printFile(1, buffer);
                ffree(buffer);
                ffree(display_name);
            }

            addShoppingListInfo(&realm->maester, filename_0x14, md5sum_0x14, atoi(file_size_0x14));
            sendAckPledge(realm, trama_rebuda.origin);

            ffree(filename_0x14);
            ffree(file_size_0x14);
            ffree(md5sum_0x14);

            break; 

        case 0x15: 
            char* received_list = NULL;
            char* rute_received_list = NULL;    

            //print("Receiving shopping list data...\n");

            int data_len = ((unsigned char)trama_rebuda.data_length[0] << 8) |(unsigned char)trama_rebuda.data_length[1];

            int idx = findRouteIndex(&realm->maester, trama_rebuda.origin);
            if (idx == -1) {
                // asprintf(&buffer, ">>> [DEBUG] No route found for %s.\n$ ", trama_rebuda.origin);
                // printFile(1, buffer);
                // ffree(buffer);
                return;
            }

            char* kingdom_lower = malloc(strlen(realm->maester.routes[idx].kingdom) + 1);
            strcpy(kingdom_lower, realm->maester.routes[idx].kingdom);
            toLowerCase(kingdom_lower);

            asprintf(&received_list, "%sfrom%s_desiredlist.txt", realm->maester.user_dir, kingdom_lower);
            
            PendingList snapshot; 
            if (getShoppingListInfo(&realm->maester, received_list, &snapshot) == -1) {
                print("No shopping list info found for the received data.\n");
                ffree(received_list);
                break;
            }

            asprintf(&rute_received_list, "%s/%sfrom%s_desiredlist.txt", realm->maester.user_dir, realm->maester.user_dir, kingdom_lower);
            

            // asprintf(&buffer, "\n>>> [DEBUG] rute_received_list = %s\n$ ", rute_received_list);
            // printFile(1, buffer);
            // ffree(buffer); 

            if (snapshot.current_fileSize == 0) {
                int fd_reset = open(rute_received_list, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                close(fd_reset);
            }

            int fd_list = open(rute_received_list, O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd_list >= 0) {
                char* bin_data = extractBinData(received_buffer, data_len);
                if (bin_data) {
                    write(fd_list, bin_data, data_len);
                    free(bin_data);
                }
                close(fd_list);
                
                snapshot.current_fileSize += data_len;
                updateShoppingListSize(&realm->maester, snapshot.filename, snapshot.current_fileSize);
                
                if (snapshot.current_fileSize >= snapshot.fileSize) {
                    char* calculated_md5 = NULL;

                    if (getMd5sum(rute_received_list, &calculated_md5) == 0) {
                        if (strcmp(calculated_md5, snapshot.md5sum) == 0) {
                            removeShoppingListInfo(&realm->maester, snapshot.filename);
                            //print("Shopping list received successfully!\n");
                            sendAck32Pledge(realm, 1, trama_rebuda.origin); 

                            usleep(200000);

                            int validation_result = processShoppingList_REMOVE(realm, rute_received_list); 
                            
                            Trama trama_resp_cmd;
                            trama_resp_cmd = buildTrama0x16(realm, kingdom_lower, validation_result);

                            Route route_back;
                            parseRoute(trama_rebuda.origin, &route_back.ip, &route_back.port);
                            int res = sendTramaAsClient(route_back, &trama_resp_cmd);
                            if (res != 0) {
                                print("CONNECTION ERROR: Something happened trying to send order response.\n$ ");
                            }
                            ffree(route_back.ip);
                            ffree(route_back.port);
                            
                            if (validation_result == PRODUCT_OK) {
                                print("Order processed successfully. Stock updated.\n$ ");
                            } else if (validation_result == PRODUCT_NOT_FOUND) {
                                print("Non-existent products in the shopping list. The vaults stand empty; the order cannot be fulfilled.\n$ ");
                            } else if (validation_result == PRODUCT_NOT_ENOUGH) {
                                print("Some products in the shopping list have insufficient stock. The vaults stand empty; the order cannot be fulfilled.\n$ ");
                            }
                                                        
                        } else {
                            removeShoppingListInfo(&realm->maester, snapshot.filename);
                            print("Error in shopping list transfer: MD5 checksum does not match.\n");
                            sendAck32Pledge(realm, 0, trama_rebuda.origin); 
                        }
                    } else {
                        removeShoppingListInfo(&realm->maester, snapshot.filename);
                        print("Error calculating MD5 checksum for the received shopping list.\n");
                        sendAck32Pledge(realm, 0, trama_rebuda.origin); 
                    }
                    
                    ffree(calculated_md5);
                }
            } 

            ffree(kingdom_lower);
            ffree(received_list);
            ffree(rute_received_list);
            ffree(snapshot.filename);
            ffree(snapshot.md5sum);
            break;

        case 0x16: 
            char* trade_response = NULL;

            //print("HE LLEGADO AL 0x16!\n");
            
            pos = 0;
            pos = readUntil(trama_rebuda.data, '$', &trade_response, pos);
            route_idx = findRouteIndex(&realm->maester, trama_rebuda.origin);

            // asprintf(&buffer, ">>> [DEBUG] route_idx: %d\n$ ", route_idx);
            // printFile(1, buffer);
            // ffree(buffer);

            if (route_idx != -1) {
                envoy_idx = getEnvoyID(2, realm->maester.routes[route_idx].kingdom, realm);
            } else {
                // asprintf(&buffer, ">>> [DEBUG] No route found for origin %s in 0x16.\n$ ", trama_rebuda.origin);
                // printFile(1, buffer);
                // ffree(buffer);
                envoy_idx = -1;
            }

            //printar trade response con buffer debug
            // asprintf(&buffer, "\n>>> [DEBUG] Trade validation response received: %s\n$ ", trade_response);
            // printFile(1, buffer);
            ffree(buffer);

            if (envoy_idx != -1) {
                if (strcmp(trade_response, "OK") == 0) {
                    //print("OK\n");
                    notifyMidMissionEnvoyResult(realm, envoy_idx, TRADE_VALIDATION_OK);
                } else if (strcmp(trade_response, "REJECT&UNKNOWN_PRODUCT") == 0) {
                    //print("PRODUCT_NOT_FOUND\n");
                    notifyMidMissionEnvoyResult(realm, envoy_idx, TRADE_VALIDATION_PRODUCT_NOT_FOUND);
                } else {
                    //print("NOT_ENOUGH\n");
                    notifyMidMissionEnvoyResult(realm, envoy_idx, TRADE_VALIDATION_NOT_ENOUGH);
                }
            }
            ffree(trade_response);
            break;

        case 0x21: 
            char* unknown_realm_name = NULL;
            char* prefix = NULL;
            int pos_0x21 = 0;
            char* display_name = NULL;

            pos_0x21 = readUntil(trama_rebuda.data, '&', &prefix, pos_0x21);
            pos_0x21 = readUntil(trama_rebuda.data, '$', &unknown_realm_name, pos_0x21);
            ffree(prefix);
            setDefaultKingdomName(unknown_realm_name, &display_name);
            asprintf(&buffer, "\n>>> Error: The path to %s is unknown.\n$ ", display_name);
            printFile(1, buffer);
            ffree(buffer);
            ffree(display_name);
            toUpper(unknown_realm_name);
            
            pthread_mutex_lock(&realm->maester.envoy_mutex);
            for (int i = 0; i < realm->maester.num_envoys; i++) {
                if (realm->maester.envoys[i].ocupat == 1 && strcmp(realm->maester.envoys[i].realm_target, unknown_realm_name) == 0) {
                    pthread_mutex_unlock(&realm->maester.envoy_mutex);
                    abortEnvoyMission(realm, i); 
                    pthread_mutex_lock(&realm->maester.envoy_mutex);
                }
            }
            pthread_mutex_unlock(&realm->maester.envoy_mutex);
            ffree(unknown_realm_name);
            break;
        
        
        case 0x25:
            char* auth_prefix = NULL;
            char* sender_realm = NULL;

            pos = 0; 
            pos = readUntil(trama_rebuda.data, '&', &auth_prefix, pos);
            pos = readUntil(trama_rebuda.data, '$', &sender_realm, pos);
            toUpper(sender_realm);

            MissionPacket packet_not_ally;
            memset(&packet_not_ally, 0, sizeof(MissionPacket));
            packet_not_ally.mission_type = ALLY_NOT_AUTHENTICATED;

            int envoy_idx_not_ally = getEnvoyID(3, sender_realm, realm);
            if (envoy_idx_not_ally == -1) {
                envoy_idx_not_ally = getEnvoyID(2, sender_realm, realm);
            } 

            if (envoy_idx_not_ally != -1) {
                write(realm->maester.envoys[envoy_idx_not_ally].fd_to_fill, &packet_not_ally, sizeof(MissionPacket));
            }

            ffree(auth_prefix);
            ffree(sender_realm);
            break;

        case 0x27:
            idx = findRouteIndex(&realm->maester, trama_rebuda.origin);
            if (idx != -1) {

                //eliminar su historial del realm
                realm->maester.routes[idx].aliat = 0;
                
                removeRequestedPledge(&realm->maester, realm->maester.routes[idx].kingdom);
                char* removed_ip = NULL;
                removePendingPledge(&realm->maester, realm->maester.routes[idx].kingdom, &removed_ip);
                if (removed_ip != NULL) {
                    ffree(removed_ip);
                }

                setDefaultKingdomName(realm->maester.routes[idx].kingdom, &display_name);
                if (realm->maester.in_trade_mode == 1) {
                    asprintf(&buffer, "\n>>> Alliance %s has been disconnected.\n(trade)> ", display_name);
                } else {
                    asprintf(&buffer, "\n>>> Alliance %s has been disconnected.\n$ ", display_name);
                }
                printFile(1, buffer);
                ffree(buffer);
                ffree(display_name);
            }
            break;
        
        case 0x31:
            
            break;
        
        case 0x32:
                
            break;
        default:
            break;
    }
}

int resendTramaBuffer(Route route, char* buffer) {
    char* dest_ip = route.ip;
    char* dest_port_base = route.port;

    if (dest_ip == NULL || dest_port_base == NULL) return -1;

    int port_base = atoi(dest_port_base);
    if (port_base == 0) {
        return -1; 
    }

    int port_connect = port_base;
    int fd_client = openClientConn(dest_ip, port_connect);
    
    if (fd_client < 0) {
        return -1;
    }

    write(fd_client, buffer, TRAMA_SIZE);
    close(fd_client);
    return 0;
}

void processTramaAsNotDestination(Trama trama_rebuda, char* received_buffer, Realm* realm) {
    char* buffer = NULL;
    char* display_name = NULL; 
    int pos; 
    Route dest_route;
    int envoy_idx;
    int ally; 
    int forward_error = 0; 

    switch (trama_rebuda.type) {
        case 0x31:
            char* ack_response = NULL;
            char* realm_sending_ack = NULL;

            pos = 0; 
            pos = readUntil(trama_rebuda.data, '&', &ack_response, pos);
            pos = readUntil(trama_rebuda.data, '$', &realm_sending_ack, pos);

            toUpper(realm_sending_ack);
            ally = alreadyAlly(realm_sending_ack, &realm->maester);

            if (!ally) {
                envoy_idx = getEnvoyID(1, realm_sending_ack, realm);
                if (envoy_idx == -1) {

                    //Esborro realm de la llista de solicitats
                    char* realm_sending_ack_route = NULL; 
                    getPendingPledgeIP(&realm->maester, realm_sending_ack, &realm_sending_ack_route); 
                    
                    if (isAcceptedPledge(&realm->maester, realm_sending_ack)) {
                        //TODO: OJO!
                        Route route;
                        parseRoute(realm_sending_ack_route, &route.ip, &route.port);
                        ffree(realm_sending_ack_route);

                        removePendingPledge(&realm->maester, realm_sending_ack, &realm_sending_ack_route);
                        
                        makeAliat(realm, realm_sending_ack, route);
                        //Mostrar missatge Nova Aliança
                        setDefaultKingdomName(realm_sending_ack, &display_name);
                        asprintf(&buffer, "Alliance with %s established.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(route.port); 
                        ffree(route.ip);
                        ffree(display_name);
                        toUpper(realm_sending_ack);
                    } else {
                        removePendingPledge(&realm->maester, realm_sending_ack, &realm_sending_ack_route);
                        //Mostrar missatge Rejected Alliance
                        makeNoAliat(realm, realm_sending_ack);

                        setDefaultKingdomName(realm_sending_ack, &display_name);
                        asprintf(&buffer, "Alliance with %s has been rejected.\n$ ", display_name);
                        printFile(1, buffer);
                        ffree(buffer);
                        ffree(display_name);
                        toUpper(realm_sending_ack);
                    }
                    ffree(realm_sending_ack_route); 
                } else {
                    envoy_idx = getEnvoyID(1, realm_sending_ack, realm);
                    continueEnvoyMission(realm, envoy_idx); 
                }
            } else {
                envoy_idx = getEnvoyID(2, realm_sending_ack, realm);  //Para saber si es de products o de trade

                if (envoy_idx != -1) { //estic esperant un 0x31 de start trade de ese realm
                    //aqui seria mission del envoy
                    //print("Acabo de recibir el 0x31 (ACK fitxer) de la llista de la compra!\n");

                    //Route route_list = findRoute(realm, realm_sending_ack);
                    continueEnvoyMission(realm, envoy_idx);
                } else {
                    char* stock_filepath = NULL;
                    asprintf(&stock_filepath, "%s_stock.db", realm->maester.user_dir);
                    sendStockFile(realm, realm_sending_ack, stock_filepath);
                    ffree(stock_filepath);
                }

            }

            ffree(ack_response);
            ffree(realm_sending_ack);
            break;

        case 0x32:
            char* check = NULL; 
            char* realm_origin_name = NULL; 
            pos = 0; 
            pos = readUntil(trama_rebuda.data, '&', &check, pos); 
            pos = readUntil(trama_rebuda.data, '$', &realm_origin_name, pos);
            
            //gestionar la ACKmd5sum
            toUpper(realm_origin_name);
            ally = alreadyAlly(realm_origin_name, &realm->maester);  
            if (ally) { //MD5SUM de lista de la compra
                envoy_idx = getEnvoyID(2, realm_origin_name, realm); 
                if (envoy_idx != -1) {
                    if (strcmp(check, "CHECK_KO") == 0) {
                        print("The file has been sent wrong!\n$ ");
                        abortEnvoyMission(realm, envoy_idx);
                    } else {
                        //print("La llista de la compra s'ha rebut bé!\n$ ");
                        continueEnvoyMission(realm, envoy_idx);
                    }
                }
            } else { //MD5SUM de stock
                envoy_idx = getEnvoyID(1, realm_origin_name, realm);
                if (strcmp(check, "CHECK_KO") == 0) {
                    //print("TRAMA_0x32, checksum incorrecte");
                    removeRequestedPledge(&realm->maester, realm_origin_name);
                    abortEnvoyMission(realm, envoy_idx);
                } else {
                    //print("TRAMA_0x32, checksum correcte");
                    continueEnvoyMission(realm, envoy_idx);
                }

            }

            ffree(check); 
            ffree(realm_origin_name); 
            break;

        case 0x69: //he rebut NACK.
            pos = 0; 
            char* realm_sending_nack;
            char* removed_ip_port = NULL;

            readUntil(trama_rebuda.data, '&', &realm_sending_nack, pos);
            if (isAcceptedPledge(&realm->maester, realm_sending_nack) || isRejectedPledge(&realm->maester, realm_sending_nack)) {
                char* display_name_nack = NULL;
                setDefaultKingdomName(realm_sending_nack, &display_name_nack);
                asprintf(&buffer, "Alliance  with %s failed.\n", display_name_nack);
                printFile(1, buffer);
                ffree(buffer);
                ffree(display_name_nack);
                print("Time exceeded for pledge response.\n$ "); 
                removePendingPledge(&realm->maester, realm_sending_nack, &removed_ip_port);
            }
            ffree(realm_sending_nack);
            ffree(removed_ip_port); 
            break;
        
        case 0x21: //he rebut falta de path
            char* unknown_realm_name = NULL;
            char* prefix = NULL;
            int pos_0x21 = 0;
            char* display_name = NULL;

            pos_0x21 = readUntil(trama_rebuda.data, '&', &prefix, pos_0x21);
            pos_0x21 = readUntil(trama_rebuda.data, '$', &unknown_realm_name, pos_0x21);
            ffree(prefix);
            setDefaultKingdomName(unknown_realm_name, &display_name);
            asprintf(&buffer, "\n>>> Error: The path to %s is unknown.\n$ ", display_name);
            printFile(1, buffer);
            ffree(buffer);
            ffree(display_name);
            toUpper(unknown_realm_name);
            
            pthread_mutex_lock(&realm->maester.envoy_mutex);
            for (int i = 0; i < realm->maester.num_envoys; i++) {
                if (realm->maester.envoys[i].ocupat == 1 && strcmp(realm->maester.envoys[i].realm_target, unknown_realm_name) == 0) {
                    pthread_mutex_unlock(&realm->maester.envoy_mutex);
                    abortEnvoyMission(realm, i); 
                    pthread_mutex_lock(&realm->maester.envoy_mutex);
                }
            }
            pthread_mutex_unlock(&realm->maester.envoy_mutex);
            ffree(unknown_realm_name);
            break;
        

        //Trames a reenviar
        case 0x01: //He interceptat Pledge Realm 
            char* realm_origen;
            
            pos = 0; 
            pos = readUntil(trama_rebuda.data, '&', &realm_origen, pos); 
            dest_route = findRoute(realm, trama_rebuda.dest_kingdom);

            forward_error = 0; 

            if (dest_route.ip == NULL) {
                pos = 0;
                asprintf(&buffer, "\n>>> Error: Kingdom %s not found. Sending error to %s.\n$ ", trama_rebuda.dest_kingdom, trama_rebuda.origin);
                printFile(1, buffer);
                ffree(buffer);
                forward_error = 1; 
            } else {
                int res_0x01_resend = resendTramaBuffer(dest_route, received_buffer);
                if (res_0x01_resend != 0) {
                    print("CONNECTION ERROR: Something happened trying to forward pledge request\n");
                    print("Sending error back to origin...\n$ ");
                    forward_error = 1;
                }
            }

            if (forward_error == 1) {
                Trama trama_unknown = buildTrama0x21(realm, realm_origen, trama_rebuda.dest_kingdom); 

                Route route_back;
                parseRoute(trama_rebuda.origin, &route_back.ip, &route_back.port);
                sendTramaAsClient(route_back, &trama_unknown);
                ffree(route_back.ip);
                ffree(route_back.port);
                ffree(realm_origen);
                break;
            }

            asprintf(&buffer, "\n>>> Received hop: %s → %s\nFound route: %s → %s:%s\nForwarding PLEDGE request...\n$ ", realm_origen, trama_rebuda.dest_kingdom, dest_route.kingdom, dest_route.ip, dest_route.port);
            printFile(1, buffer);
            ffree(buffer);
            ffree(realm_origen);
            break;

        case 0x02:
        case 0x11:
        case 0x13:
            dest_route = findRoute(realm, trama_rebuda.dest_kingdom);

            forward_error = 0; 

            int idx_ori = findRouteIndex(&realm->maester, trama_rebuda.origin);
            char* nom_origen = NULL; 
            if (idx_ori != -1) {
                nom_origen = realm->maester.routes[idx_ori].kingdom;
            } else {
                nom_origen = "UNKNOWN";
            }

            if (dest_route.ip == NULL) {
                asprintf(&buffer, "\n>>> Error: Kingdom %s not found. Sending error...\n$ ", trama_rebuda.dest_kingdom);
                printFile(1, buffer);
                ffree(buffer);
                forward_error = 1; 
            } else {
                int res_resend = resendTramaBuffer(dest_route, received_buffer);
                if (res_resend != 0) {
                    print("CONNECTION ERROR: Something happened trying to forward request\n");
                    print("Sending error back to origin...\n$ ");
                    forward_error = 1;
                }
            }

            if (forward_error == 1) {
                Trama trama_unknown = buildTrama0x21(realm, nom_origen, trama_rebuda.dest_kingdom);
                
                calcularChecksum(&trama_unknown);
                
                Route route_back;
                parseRoute(trama_rebuda.origin, &route_back.ip, &route_back.port);
                sendTramaAsClient(route_back, &trama_unknown);
                ffree(route_back.ip);
                ffree(route_back.port);
                break;
            }

            if (trama_rebuda.type == 0x11) {
                asprintf(&buffer, "\n>>> Received hop: %s → %s\nFound route: %s → %s:%s\nForwarding LIST PRODUCTS request...\n$ ", nom_origen, trama_rebuda.dest_kingdom, dest_route.kingdom, dest_route.ip, dest_route.port);
                printFile(1, buffer);
                ffree(buffer);
            }
            break;

        default: 
            break;
    }
}

void* handle_connection(void* arg) {
    HandleConnectionArgs* args = (HandleConnectionArgs*)arg;

    int fd_client = args->fd_client;
    Realm* realm = args->realm; 
    free(args);
    
    char buffer[TRAMA_SIZE];
    memset(buffer, 0, sizeof(buffer));

    int bytes_llegits = 0; 
    
    do {
            bytes_llegits = read(fd_client, buffer, TRAMA_SIZE);
            //Possibles errors en la recepció de la trama
            if (bytes_llegits != TRAMA_SIZE && bytes_llegits > 0) {
                print("ERROR: Trama incompleta rebuda. Enviant NACK HOP anterior\n");
                //? enviar hop anterior?
                close(fd_client);
                return NULL;
            } 

            if (bytes_llegits == TRAMA_SIZE) {
                Trama trama_rebuda = fillTrama(buffer); 

                //showTrama(trama_rebuda, fd_client, 0);
                
                if (!checkChecksum(buffer)) {
                    print("ERROR: Checksum incorrecte. Enviant NACK HOP anterior\n"); 
                    sendNack(trama_rebuda.origin, "x"); //? depenent del que responguin al correu
                    close(fd_client);
                    return NULL;
                }

                int dest = iAmDestination(trama_rebuda, &realm->maester);
                if (dest) {
                    //print("I AM DESTINATION");
                    processTramaAsDestination(trama_rebuda, buffer, realm);
                } else {
                    //print("I'M NOT DESTINATION");
                    processTramaAsNotDestination(trama_rebuda, buffer, realm);
                }
            }
    } while (bytes_llegits > 0);

    close(fd_client);
    return NULL; 
}

void sendDisconnect(Realm* realm) {
    int res = 0; 
    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (realm->maester.routes[i].aliat == 1) {
            Trama trama_disconnect = buildTrama0x27(realm, realm->maester.routes[i].kingdom);
            res = sendTramaAsClient(realm->maester.routes[i], &trama_disconnect);

        }
    }
    if (res != 0) {
        print("CONNECTION ERROR: Couldn't disconnect from all realms due connection problems.\n$ ");
    }
}

//FUNONS DE NETEJA
//!NEW para limpiar sockets
void ctrlC_cleanupSocket(void* arg) {
    int* fd = (int*)arg;
    if (*fd > 0) {
        close(*fd);
    }
}


//!EDITAT PER ALEXIA
void* listenerThread(void* arg) {
    Realm* realm = (Realm*) arg;

    char* realm_ip = realm->maester.listening_ip;
    int listeninig_port = atoi(realm->maester.listening_port);

    int fd_socket = openListenConn(realm_ip, listeninig_port);
    if (fd_socket == ERR_CODE_SOCKET) {
        return NULL;
    }

    fd_set readfds; 
    while (!quit) {
        FD_ZERO(&readfds);
        FD_SET(fd_socket, &readfds);

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 500000;
        int res = select(fd_socket + 1, &readfds, NULL, NULL, &tv);

        if (quit) {
            break; 
        }
        if (res == 0) { //timeout
            continue; 
        }

        if (res < 0) { //error en el select
            print(ERR_ACCEPT);
            break;
        } 

        int fd_client = accept(fd_socket, NULL, NULL); //?Ens interessa saber la IP del client
        if (fd_client < 0) {
            print(ERR_ACCEPT);
        } else {
            HandleConnectionArgs* args = malloc(sizeof(HandleConnectionArgs));
            if (args != NULL) {
                args->fd_client = fd_client;
                args->realm     = realm;

                pthread_t client_thread;
                if (pthread_create(&client_thread, NULL, handle_connection, (void*)args) != 0) {
                    print("Error creating client thread\n");
                    close(fd_client);
                    free(args);
                } else {
                    pthread_detach(client_thread);  //!quan el fil acaba, allibera els seus recursos automàticament
                }
            } else {
                close(fd_client);
            }
        }
    }

    close(fd_socket);
    return NULL;
}

long getFilesize(char* filename) {
    struct stat st;
    
    if (stat(filename, &st) == 0) {
        return st.st_size;
    }
    return -1;
}

int getMd5sum(char* filename, char** md5sum) {
    int fd[2];
    pid_t pid;
    toLowerCase(filename);

    if (pipe(fd) == -1) {
        print("Pipe error\n");
        return -1;
    }

    pid = fork();
    if (pid == -1) {
        print("Fork error\n");
        return -1;
        
    } else {

        if (pid == 0) {
            close(fd[0]);
            dup2(fd[1], 1);
            close(fd[1]);

            //Execució de md5sum
            char* args[] = {"md5sum", filename, NULL};
            execvp("md5sum", args);
            exit(1); 

        } else {
            close(fd[1]);
            wait(NULL);
            parseFile(fd[0], md5sum, ' ');

            if (md5sum == NULL) {
                return -1;
            }
            close(fd[0]);
        }
    }
    return 0;
}

void write_all(int fd_client, Trama *trama) {
    int i;
    int offset = 0;

    TransmissionBuffer trans_buff; 
    memset(trans_buff, 0, TRAMA_SIZE);

    trans_buff[offset] = trama->type;
    offset += 1;

    for (i = 0; i < 20; i++) {
        trans_buff[offset + i] = trama->origin[i];
    }
    offset += 20;

    for (i = 0; i < 20; i++) {
        trans_buff[offset + i] = trama->dest_kingdom[i];
    }
    offset += 20;

    for (i = 0; i < 2; i++) {
        trans_buff[offset + i] = trama->data_length[i];
    }
    offset += 2;

    for (i = 0; i < DATA_SIZE; i++) {
        trans_buff[offset + i] = trama->data[i];
    }
    offset += DATA_SIZE;

    for (i = 0; i < 2; i++) {
        trans_buff[offset + i] = trama->checksum[i];
    }

    if (write(fd_client, trans_buff, TRAMA_SIZE) != TRAMA_SIZE) {
        print("ERROR: El 'write' de la trama ha fallat");
    }
}



int sendTramaAsClient(Route route, Trama* trama_to_send) {
    char* dest_ip = route.ip;
    char* dest_port_base = route.port;

    if (dest_ip == NULL || dest_port_base == NULL) return -1;

    //printf("ruta: %s, %s\n", dest_ip, dest_port_base);
    int port_base = atoi(dest_port_base);
    if (port_base == 0) {
        return -1;
    }

    int port_connect = port_base;
    int fd_client = openClientConn(dest_ip, port_connect);
    
    if (fd_client < 0) {
        return -1;
    }

    calcularChecksum(trama_to_send);

    //showTrama(*trama_to_send, 0, 1);

    write_all(fd_client, trama_to_send);
    close(fd_client);

    return 0; 
}

void sendNack(char* dest_route_str, char* realm_name) {
    Trama nack = buildTrama0x69(realm_name);

    Route route_desti;
    parseRoute(dest_route_str, &route_desti.ip, &route_desti.port);
    int res_nack = sendTramaAsClient(route_desti, &nack);
    if (res_nack != 0) {
        print("CONNECTION ERROR: Something happened trying to send NACK\n");
    }
    ffree(route_desti.ip);
    ffree(route_desti.port);
}

void sendAckPledge(Realm* realm, char* dest_route) { 
    Trama ack = buildTrama0x31(realm);

    Route route_desti;
    parseRoute(dest_route, &route_desti.ip, &route_desti.port); 
    int res_ack = sendTramaAsClient(route_desti, &ack);
    if (res_ack != 0) {
        print("CONNECTION ERROR: Something happened trying to send ACK");
    }
    ffree(route_desti.port); 
    ffree(route_desti.ip); 
}

