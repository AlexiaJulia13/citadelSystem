#include "commands.h"

void* commandLoopThread(void* arg) {
    Realm* realm = (Realm*)arg;
    char* command;
    do {
        command = scanCommand();
        if (command == NULL && quit == 1) {
            break; 
        }
        if (executeCommand(command, realm) == 1) {
            quit = 1;
        }
    } while (!quit);
    return NULL;
}

void splitCommand(char* command, char*** splited_command) {
    char** words = NULL;
    int num_words = 0;
    char* word;

    word = strtok(command, " \n"); 

    while (word != NULL){
        char** temp_words = (char**)realloc(words, (num_words + 1) * sizeof(char*));
        if (temp_words == NULL) {
            ffree(words);
            *splited_command = NULL;
            print("Realloc error");
            return;
        }
        words = temp_words;

        words[num_words] = word;
        num_words++;

        word = strtok(NULL, " \n"); 
    }

    char** temp_words = (char**)realloc(words, (num_words + 1) * sizeof(char*));
    if (temp_words == NULL){
        free(words);
        *splited_command = NULL;
        print("Realloc error");
        return;
    }
    words = temp_words;

    words[num_words] = NULL;

    *splited_command = words;
}

void adjustName(const char *original_name, char **adjusted_name) {
    int length = strlen(original_name);

    if (length < 16) {
        if (length < 8){
            asprintf(adjusted_name, "%s\t\t\t", original_name);
        }else{
            asprintf(adjusted_name, "%s\t\t", original_name);
        }
    } else {
        if (length < 24){
            asprintf(adjusted_name, "%s\t", original_name);
        }
    }
}

int assignMission(Realm* realm, int type, char* target_realm, char* sigil) {
    int envoy_idx = -1;

    char* upper_target_realm = malloc(strlen(target_realm) + 1);
    strcpy(upper_target_realm, target_realm);
    toUpper(upper_target_realm);

    Route dest_route = findRoute(realm, upper_target_realm);

    if (dest_route.ip == NULL || dest_route.port == NULL) {
        ffree(upper_target_realm); 
        return CONNECTION_ERROR;
    }

    pthread_mutex_lock(&realm->maester.envoy_mutex);
    for (int i = 0; i < realm->maester.num_envoys; i++) {
        if (realm->maester.envoys[i].ocupat == 0) {
            envoy_idx = i;
            realm->maester.envoys[i].ocupat = 1;
            realm->maester.envoys[i].mission_type = type;
            ffree(realm->maester.envoys[i].realm_target);

            realm->maester.envoys[i].realm_target = upper_target_realm;
            break;
        }
    }
    pthread_mutex_unlock(&realm->maester.envoy_mutex);

    if (envoy_idx == -1) {
        ffree(upper_target_realm); 
        return NON_DISPONIBLE;
    }

    MissionPacket packet;
    packet.mission_type = type;
    memset(packet.realm_target, 0, 50);
    strncpy(packet.realm_target, upper_target_realm, 49);
    memset(packet.ip, 0, 20);
    strncpy(packet.ip, dest_route.ip, 19);
    memset(packet.port, 0, 10);
    strncpy(packet.port, dest_route.port, 9);
    memset(packet.extra_data, 0, 100);
    
    switch (type) {
        // PLEDGE
        case 1:
            strncpy(packet.extra_data, sigil, 99);
            break;
        // TRADE
        case 2: 
            
            break;
        // LIST PRODUCTS
        case 3: 
            
            break;
        default:
            break;
    }

    write(realm->maester.envoys[envoy_idx].fd_to_fill, &packet, sizeof(MissionPacket));
    SEM_signal(&realm->maester.envoy_mission_sems[envoy_idx]);

    return envoy_idx;
}

void listProducts(Realm* realm){
    char* buffer;
    char* adjusted_name = NULL;
    print("--- Trade Ledger ---\n");
    print("Item\t\t\t| Value (Gold)\t| Weight (Stone)\n");
    print("--------------------------------------------------------\n");

    for(int i = 0; i < realm->inventory.num_products; i++){
        adjustName(realm->inventory.products[i].name, &adjusted_name);
        asprintf(&buffer, "%s| %d\t\t| %1.f\n", adjusted_name, realm->inventory.products[i].amount, realm->inventory.products[i].weight);
        printFile(1, buffer);
        ffree(adjusted_name);
        ffree(buffer);
    }
    print("--------------------------------------------------------\n");
    asprintf(&buffer, "Total Entries: %d\n", realm->inventory.num_products);
    printFile(1, buffer);
    ffree(buffer);
    print("\n");
    print("$ ");
}

int listProductsFromAlly(Realm* realm, char* realm_name, Route ally_route) {
    char* buffer = NULL;
    Trama trama_pledge = buildTrama0x11(realm, realm_name);
    int res = sendTramaAsClient(ally_route, &trama_pledge);
    
    if (res != 0) {
        print("CONNECTION ERROR: Error sending list products request. No forwarding available.\n");
        asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", realm_name);
        print(buffer);
        ffree(buffer);
        return -1; 
    }

    return 0;
}

void listRealms(Realm* realm){
    char* buffer;
    char* realm_name_display; 

    print("\n");
    for(int i = 1; i < realm->maester.num_routes; i++){
        setDefaultKingdomName(realm->maester.routes[i].kingdom, &realm_name_display);
        asprintf(&buffer, "- %s\n", realm_name_display);
        printFile(1, buffer);
        ffree(buffer);
        ffree(realm_name_display);
    }
    print("\n");
    print("$ ");
}


int checkRealmExists(Realm* realm, char* realm_name){
    int exists = 0; 
    char* upper = malloc(strlen(realm_name) + 1);
    strcpy(upper, realm_name);
    toUpper(upper);
    for(int i = 0; i < realm->maester.num_routes && !exists; i++){
        if(strcmp(realm->maester.routes[i].kingdom, upper) == 0){
            exists = 1; 
        }
    }
    ffree(upper);
    return exists;
}

char* scanTrade(){
    char* str = NULL;
    print("(trade)> ");
    parseFile(0, &str, '\n');
    return str;
}

int isPendingPledge(Maester* maester, char *realm_name){
    int pending = 0; 

    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);

    for(int i = 0; i < maester->num_envoys && !pending; i++){
        if(maester->envoys[i].mission_type == 1 && maester->envoys[i].realm_target != NULL){
            if(strcmp(maester->envoys[i].realm_target, upper_realm_name) == 0){
                pending = 1;
            }
        }    
    }
    ffree(upper_realm_name);
    return pending;
}

int howManyProducts(Product* products, int num_products, char* product_name) {
    int total = 0; 

    for (int i = 0; i < num_products; i++) {
       if (strcmp(products[i].name, product_name) == 0) {
            total += products[i].amount;
        }
    }

    return total;
}

int incorrectTradeFormat(char** splitted_trade, int num_arguments, char** current_object, int* current_quantity) {
    //ordre correcta: SEND/ADD <PRODUCT_NAME> <amount>
    toUpper(splitted_trade[0]);
    
    if (strcmp(splitted_trade[0], "SEND") != 0 && strcmp(splitted_trade[0], "ADD") != 0 && strcmp(splitted_trade[0], "REMOVE") != 0 && strcmp(splitted_trade[0], "CANCEL") != 0) {
        return 1;
    }

    if (strcmp(splitted_trade[0], "SEND") == 0) {
        if (num_arguments == 1) {
            return 0;
        } else {
            return 1;
        }
    } 

    if (strcmp(splitted_trade[0], "CANCEL") == 0) {
        if (num_arguments == 1) {
            return 0;
        } else {
            return 1;
        }
    } 

    //té 3 arguments mínim
    if (num_arguments < 3) {
        return 1; 
    }

    for (int i = 1; i < num_arguments - 1; i++) {
        char* temp = realloc(*current_object, (strlen(*current_object) + strlen(splitted_trade[i]) + 2) * sizeof(char));
        if (temp == NULL) {
            print("Realloc error\n");
            return 1;
        }
        *current_object = temp;
        if (strlen(*current_object) > 0) {
            strcat(*current_object, " ");
            strcat(*current_object, splitted_trade[i]);
        } else {
            strcpy(*current_object, splitted_trade[i]);
        }
    }
    
    if (!validNumberInput(splitted_trade[num_arguments - 1], 9999, 0)) {
        return 1; 
    }

    *current_quantity = atoi(splitted_trade[num_arguments - 1]);

    return 0; 
}

int checkSigilFile(char* img_url, Maester* maester) {
    pthread_mutex_lock(&maester->pledge_mutex); //!lock mutex
    char* sigil_aux = NULL;
    char* kingdom_lower;
    int result = -1;

    char* local_kingdom_lower = malloc(strlen(maester->kingdom) + 1);
    strcpy(local_kingdom_lower, maester->kingdom);
    toLowerCase(local_kingdom_lower);
    
    char* local_sigil = NULL;
    asprintf(&local_sigil, "%s.png", local_kingdom_lower);
    ffree(local_kingdom_lower);
    
    if (strcmp(local_sigil, img_url) == 0) {
        ffree(local_sigil);
        pthread_mutex_unlock(&maester->pledge_mutex);
        return 0;
    }
    ffree(local_sigil);
    
    for (int i = 0; i < maester->num_routes; i++) {
        kingdom_lower = malloc(strlen(maester->routes[i].kingdom) + 1);
        strcpy(kingdom_lower, maester->routes[i].kingdom); 
        toLowerCase(kingdom_lower);

        if (strcmp(kingdom_lower, "default") == 0) {
            ffree(kingdom_lower);

            kingdom_lower = malloc(strlen(maester->kingdom) + 1);
            strcpy(kingdom_lower, maester->kingdom);
            toLowerCase(kingdom_lower);
        }

        asprintf(&sigil_aux, "%s.png", kingdom_lower);  
        ffree(kingdom_lower);

        if (strcmp(sigil_aux, img_url) == 0) {
            ffree(sigil_aux);
            result = 0;
            break;
        }
        ffree(sigil_aux);

    }
    pthread_mutex_unlock(&maester->pledge_mutex); //!unlock mutex
    return result;
}

int pledgeRealm(Realm* realm, char* realm_dest, char* img_url, Route dest_route) {
    char* md5sum = NULL;
    char* buffer;

    if (getMd5sum(img_url, &md5sum) == -1) {
        print("Error getting md5sum of sigil.png\n$ ");
        return -1;
    }

    long filesize = getFilesize(img_url);
    if (filesize == -1) {
        print("Error getting filesize of sigil.png\n$ ");
        free(md5sum);
        return -1;
    }

    Trama trama_pledge = buildTrama0x01(realm, realm_dest, img_url, md5sum, filesize);
    ffree(md5sum);

    int resultat = sendTramaAsClient(dest_route, &trama_pledge);
    if (resultat < 0) {
        print("CONNECTION ERROR: Error sending pledge request. Envoy cannot accomplish the mission.\n$ ");
        return -1;
    } else {
        char* realm_name_display = NULL; 
        setDefaultKingdomName(realm_dest, &realm_name_display); 
        asprintf(&buffer, "Pledge sent to %s.\n$ ", realm_name_display);
        printFile(1, buffer);
        ffree(buffer);
        ffree(realm_name_display);
        return 0;
    }
}

void pledgeStatus(Realm* realm){
    char* buffer;
    char* realm_name_display = NULL;
    int empty_pledge_list = 1;

    pthread_mutex_lock(&realm->maester.pledge_mutex); //!inici mutex


    //els meus aliats
    for (int i = 0; i < realm->maester.num_routes; i++) {
        if (realm->maester.routes[i].aliat == 1) {
            setDefaultKingdomName(realm->maester.routes[i].kingdom, &realm_name_display);
            asprintf(&buffer, "- %s: ALLIED\n", realm_name_display);
            printFile(1, buffer);
            ffree(buffer);
            ffree(realm_name_display);
            empty_pledge_list = 0;
        }
    }

    //on pending, encara no m'han respost
    for (int i = 0; i < realm->maester.num_requested_pledges; i++) {
        if (realm->maester.requested_pledges[i].isAccepted == 0) {
            setDefaultKingdomName(realm->maester.requested_pledges[i].dest_realm_name, &realm_name_display);
            asprintf(&buffer, "- %s: PENDING\n", realm_name_display);
            printFile(1, buffer);
            ffree(buffer);
            ffree(realm_name_display);
            empty_pledge_list = 0;
        }
    }


    //failed, m'han dit que no o TIMEOUT
    for (int i = 0; i < realm->maester.num_requested_pledges; i++) {
        if (realm->maester.requested_pledges[i].isAccepted == -1) {
            char* current = realm->maester.requested_pledges[i].dest_realm_name;
            int already_found = 0;

            //me l'han demanat, l'he acceptat i ja es aliat
            for (int j = 0; j < realm->maester.num_routes; j++) {
                if (realm->maester.routes[j].aliat == 1 && strcmp(realm->maester.routes[j].kingdom, current) == 0) {
                    already_found = 1;
                    break;
                }
            }
            //me l'acaben de demanar
            if (!already_found) {
                for (int j = 0; j < realm->maester.num_pending_pledges; j++) {
                    if (realm->maester.pending_pledges[j].isAccepted == 0 && strcmp(realm->maester.pending_pledges[j].origin_realm_name, current) == 0) {
                        already_found = 1;
                        break;
                    }
                }
            }

            if (!already_found) {
                setDefaultKingdomName(current, &realm_name_display);
                asprintf(&buffer, "- %s: FAILED\n", realm_name_display);
                printFile(1, buffer);
                ffree(buffer);
                ffree(realm_name_display);
                empty_pledge_list = 0;
            }
        }
    }

    //pending respond: els que jo he de contestar
    for (int i = 0; i < realm->maester.num_pending_pledges; i++) {
        if (realm->maester.pending_pledges[i].isAccepted == 0) {
            setDefaultKingdomName(realm->maester.pending_pledges[i].origin_realm_name, &realm_name_display);
            asprintf(&buffer, "- %s: PENDING RESPOND\n", realm_name_display);
            printFile(1, buffer);
            ffree(buffer);
            ffree(realm_name_display);
            empty_pledge_list = 0;
        }
    }

    if (empty_pledge_list) {
        print("You have no pledges awaiting or accepted\n");
    }

    pthread_mutex_unlock(&realm->maester.pledge_mutex);
    print("$ ");
}


void pledgeRespond(Realm* realm, char* realm_dest, char* response){ 
    pthread_mutex_lock(&realm->maester.pledge_mutex);
    toUpper(realm_dest); 

    for(int i = 0; i < realm->maester.num_pending_pledges; i++) {
        if(strcmp(realm->maester.pending_pledges[i].origin_realm_name, realm_dest) == 0) {
            Trama trama_pledge = buildTrama0x03(realm, realm_dest, response); 

            Route dest_route;
            parseRoute(realm->maester.pending_pledges[i].origin_ip_port, &dest_route.ip, &dest_route.port);
            
            if (strcmp(response, "ACCEPT") == 0) {
                realm->maester.pending_pledges[i].isAccepted = 1;
            }else{
                realm->maester.pending_pledges[i].isAccepted = (-1);
            }
            pthread_mutex_unlock(&realm->maester.pledge_mutex); //!fi mutex

            int result = sendTramaAsClient(dest_route, &trama_pledge);
            if (result < 0) {
                print("Error sending pledge response. Couldn't respond to pledge\n");
            }
            ffree(dest_route.ip);
            ffree(dest_route.port);
            return;
        }
    }
    
    pthread_mutex_unlock(&realm->maester.pledge_mutex); //!fi mutex
    print("The realm has not sent a pledge request\n");
    print("$ ");
}

int processTrade(char** splitted_trade, Product** product, int* num_products, char* current_object, int current_quantity){
    if (strcmp(splitted_trade[0], "SEND") == 0) {
        return 1;
    }

    if (strcmp(splitted_trade[0], "CANCEL") == 0) {
        return 2;
    }

    int product_found = 0, product_index = 0; 
    
    for (int i = 0; i < *num_products; i++) {
        if (strcmp((*product)[i].name, current_object) == 0) {
                product_found = 1;
                product_index = i; 
                break;
        }
    }
        

    if (strcmp(splitted_trade[0], "ADD") == 0) {
        if (!product_found) {
            
            Product* temp_products = realloc(*product, (*num_products + 1) * sizeof(Product));
            if (temp_products == NULL) {
                print("Realloc error\n");
                return 2;
            }

            *product = temp_products;

            strcpy((*product)[*num_products].name, current_object);
            (*product)[*num_products].amount = current_quantity;

            (*num_products)++;
        } else {
            (*product)[product_index].amount += current_quantity;
            //print("Product already in basket\n");
        }
    } else {
        if (!product_found) {
            print("This product wasn't added to the basket.\n");
        } else {
            if ((*product)[product_index].amount > current_quantity) {
                (*product)[product_index].amount -= current_quantity; 
            } else {
            
                //si es mas se borran todos
                for (int j = product_index; j < *num_products - 1; j++) {
                    (*product)[j] = (*product)[j + 1]; 
                }

                (*num_products)--;

                if (*num_products == 0) {
                    free(*product);
                    *product = NULL;
                } else {
                    Product* temp_products = realloc(*product, (*num_products) * sizeof(Product));
                    if (temp_products == NULL) {
                        print("Realloc error after remove\n");
                        return 2;
                    }

                    *product = temp_products;
                }
                print("Removed all. This products is not longer in your shopping list\n");

            }
            print("Products removed successfully\n");
        }
    }

    return 0; 
}

void actShoppingList(Product* products, int num_products, char* file_name) {
    int fd;

    fd = open(file_name,  O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd<0) {
        print("Error opening shopping list file. Couldn't process trade\n");
        return;
    } else {
        for (int i = 0; i < num_products; i++) {
            write(fd, products[i].name, strlen(products[i].name));
            write(fd,"\n", 1);
            
            char* number_str = NULL; 
            intToString(products[i].amount, &number_str);
            write(fd, number_str, strlen(number_str));
            free(number_str);

            write(fd,"\n", 1);
        }
        close(fd); 
    }
}


/*Return 0:.
            He enviado lista de la compra con exito.
Return 1:   
            No se encontro lista de la compra
            trade = null
            error en md5sum al calcular
            error en filesize al calcular
*/

int startTrade(char* realm_name, Realm* realm, char* stock_path) {
    Product* products = NULL;
    int exitTrade = 0, format_error = 0, num_products = 0, num_arguments = 0; 

    char* desired_list_path; 
    char* buffer; 

    toLowerCase(realm_name);
    asprintf(&desired_list_path, "%s/%sfrom%s_desiredlist.txt", realm->maester.user_dir, realm_name, realm->maester.user_dir);

    Inventory inv = readInventory(stock_path); 
    
    print("Available products: ");
    for (int i = 0; i < inv.num_products; i++) {
        asprintf(&buffer, "%s", inv.products[i].name);
        printFile(1, buffer);
        if (i < (inv.num_products - 1)) {
            printFile(1, ", ");
        }
        ffree(buffer);
    }
    print(" .\n");


    realm->maester.in_trade_mode = 1;
    while (!exitTrade){
        char* trade = NULL;
        char* current_object = NULL;
        char** splitted_trade = NULL;
        
        trade = scanTrade();

        if (trade == NULL) {
            realm->maester.in_trade_mode = 0;
            if (!alreadyAlly(realm_name, &realm->maester)) {
                print("\n>>> Aborting trade.. The realm has disconnected.\n");
            }
            free(products);
            free(stock_path);
            free(desired_list_path);
            freeInventory(&inv);
            return 1; 
        }

        current_object = malloc(1 * sizeof(char));
        current_object[0] = '\0';
        int current_quantity = 0;
        
        splitCommand(trade, &splitted_trade);
        num_arguments = 0;
        for (int i = 0; splitted_trade[i] != NULL; i++) {
            num_arguments++;
        } 

        format_error = incorrectTradeFormat(splitted_trade, num_arguments, &current_object, &current_quantity); 

        if (format_error){
            print("Trade format incorrect\n");
        } else {
            //process trade me devuelve 0 si no hay errores y sigo cogiendo productos, 1 cuando SEND, 2 cuando CANCEL o error
            exitTrade = processTrade(splitted_trade, &products, &num_products, current_object, current_quantity);
        }
        
        ffree(current_object);
        ffree(splitted_trade);
        ffree(trade);
    }

    realm->maester.in_trade_mode = 0;

    if (exitTrade != 2){
        if (!alreadyAlly(realm_name, &realm->maester)) {
            print("\n>>> Aborting trade.. The realm has disconnected.\n$ ");
            free(stock_path);
            free(desired_list_path);
            free(products);
            freeInventory(&inv);
            return 1;
        }

        if (num_products == 0) {
            print("\n>>> The shopping list is empty. Aborting trade.\n$ ");
            free(stock_path);
            free(desired_list_path);
            free(products);
            freeInventory(&inv);
            return 1;
        }

        actShoppingList(products, num_products, desired_list_path); 

        //preparacion 0x14     

        char* md5sum = NULL;
        if (getMd5sum(desired_list_path, &md5sum) == -1) {
            print("Error in md5sum\n");
            free(stock_path);
            free(desired_list_path);
            free(products);
            freeInventory(&inv);
            return 1; 
        }

        long filesize = getFilesize(desired_list_path);
        if (filesize == -1) {
            print("Error in filesize\n");
            free(md5sum);
            free(stock_path);
            free(desired_list_path);
            free(products);
            freeInventory(&inv);
            return 1; 
        }

        char* adjusted_file_name = NULL;
        asprintf(&adjusted_file_name, "%sfrom%s_desiredlist.txt", realm_name, realm->maester.user_dir);

        Trama shoppingList_header = buildTrama0x14(realm, realm_name, adjusted_file_name, filesize, md5sum);
        
        Route route = findRoute(realm, realm_name);
        int res = sendTramaAsClient(route, &shoppingList_header);
        if (res < 0) {
            print("CONNECTION ERROR: Failed to send shopping list info.\n");
            exitTrade = 2; // trigger cancel path
        } else {
            buffer = NULL; 
            asprintf(&buffer, "Trade list has been dispatched to %s.\n$ ", realm_name);
            printFile(1, buffer);
            ffree(buffer);
        }

        free(md5sum);
        free(adjusted_file_name);
    } 
    
    free(stock_path);
    free(desired_list_path);
    free(products);
    freeInventory(&inv);
    if (exitTrade == 2) {
        print("Canceled operation\n$ ");
        return 1; 
    }

    return 0;
}

void manageListCommand(char** splited_command, Realm* realm){
    char* buffer = NULL; 
    if(strcmp(splited_command[1], "REALMS") == 0 && splited_command[2] == NULL){
        listRealms(realm);
        return;
    }

    if(strcmp(splited_command[1], "PRODUCTS") == 0 && splited_command[2] == NULL){
        listProducts(realm);
        return;
    }

    if(strcmp(splited_command[1], "PRODUCTS") == 0 && splited_command[2] != NULL && splited_command[3] == NULL){
        if(!checkRealmExists(realm, splited_command[2])){
            print("The realm does not exist. Please review the name.\n");
            print("$ ");
            return;
        }
        
        int envoy_id = assignMission(realm, 3, splited_command[2], NULL);  //le asigno la mision al convoy que toca
        if (envoy_id == NON_DISPONIBLE) {
            print("All envoys are occupied. Your command must wait.\n");
            print("$ ");
        } else if (envoy_id == CONNECTION_ERROR) {
            print("NETWORK ERROR: Default gateway is not available. Envoy cannot accomplish the mission.\n");
            asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", splited_command[2]);
            printFile(1, buffer);
            ffree(buffer);
        }
        return;
    }
    
    printListHelp();
}

int manageStartCommand(char** splited_command, Realm* realm){
    char* buffer;
    
    if(strcmp(splited_command[1], "TRADE") == 0 && splited_command[2] == NULL){
        print("Missing arguments, can’t start a trade. Please review the syntax.\n");
        print("$ ");
        return 0;
    }

    if(strcmp(splited_command[1], "TRADE") == 0 && splited_command[2] != NULL && splited_command[3] == NULL){
        if (!checkRealmExists(realm, splited_command[2])) {
            print("The realm does not exist. Please review the name.\n");
            print("$ ");
            return 0; 
        }

        //Primero revisar que hayan envoys disponibles
        //!INICIO_START_TRADE
        int envoy_id = assignMission(realm, 2, splited_command[2], NULL);
        if (envoy_id == NON_DISPONIBLE) {
            print("All envoys are occupied. Your command must wait.\n");
            print("$ ");
            return 0; 
        } else if (envoy_id == CONNECTION_ERROR) {
            print("NETWORK ERROR: Default gateway is not available. Envoy cannot accomplish the mission.\n");
            asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", splited_command[2]);
            printFile(1, buffer);
            ffree(buffer);
            return 0; 
        }
        //Fin de asignacion de mission

        if (alreadyAlly(splited_command[2], &realm->maester)) {
            //print("Direct route available (allied). No hops required.\n");
        } else {
            char* display_name = NULL;
            setDefaultKingdomName(splited_command[2], &display_name);
            asprintf(&buffer, "The gates of commerce with %s remain closed; no alliance binds you.\n$ ", display_name);
            printFile(1, buffer);
            ffree(buffer); 
            ffree(display_name);
            abortEnvoyMission(realm, envoy_id);
            return 0; 
        }
        char* realm_trade = NULL;
        setDefaultKingdomName(splited_command[2], &realm_trade);
        asprintf(&buffer, "Trade with %s begins.\n", realm_trade);
        printFile(1, buffer);
        ffree(buffer);
        ffree(realm_trade);
        print("A direct path is open; your houses are allied, and no intermediaries stand in between.\n");
    
        //Primero revisar que tenga lista de productos en el inventario!!
        char* stockPath; 
        toLowerCase(splited_command[2]);
        asprintf(&stockPath, "%s/%s_stock.db", realm->maester.user_dir, splited_command[2]);

        int list_done = alreadyListedProducts(&realm->maester, splited_command[2]);

        
        int available = list_done;
        if (!available) {
            print("No products available. Use LIST PRODUCTS first.\n");
            print("$ ");
            abortEnvoyMission(realm, envoy_id); 
            ffree(stockPath);
            return 0;
        } else {
            //Fin revision del path, si existe continuamos!!
            int interruption = startTrade(splited_command[2], realm, stockPath); 
            if (interruption != 0) {
                abortEnvoyMission(realm, envoy_id);            
            }

            return interruption;
        }
    }

    printStartHelp();
    return 0; 
}

void manageEnvoyCommand(char** splited_command, Realm* realm){
    char* buffer;
    char* buffer2;
    if(strcmp(splited_command[1], "STATUS") == 0 && splited_command[2] == NULL){
        char* realm_name_display = NULL; 
        for (int i = 0; i < realm->maester.num_envoys; i++) {
            asprintf(&buffer, "   -  Envoy %d: ", i+1);
            // controlar acces de envoy amb mutex
            if (realm->maester.envoys[i].ocupat == 0) {
                asprintf(&buffer2, "%sFREE\n", buffer);
                printFile(1, buffer2);
                ffree(buffer2);
            } else if (realm->maester.envoys[i].ocupat == 2) {
                asprintf(&buffer2, "%sOUT OF SERVICE\n", buffer);
                printFile(1, buffer2);
                ffree(buffer2);
            } else {
                setDefaultKingdomName(realm->maester.envoys[i].realm_target, &realm_name_display); 
                switch (realm->maester.envoys[i].mission_type) {
                    case 1:
                        asprintf(&buffer2, "%sON MISSION (PLEDGE to %s)\n", buffer, realm_name_display);
                        printFile(1, buffer2);
                        ffree(buffer2);
                        break;
                    case 2:
                        asprintf(&buffer2, "%sON MISSION (TRADE with %s)\n", buffer, realm_name_display);
                        printFile(1, buffer2);
                        ffree(buffer2);
                        break;
                    case 3:
                        asprintf(&buffer2, "%sON MISSION (LIST PRODUCTS to %s)\n", buffer, realm_name_display);
                        printFile(1, buffer2);
                        ffree(buffer2);
                        break;
                }
                ffree(realm_name_display); 
            }
            ffree(buffer);
        }
        print("$ ");
        return;
    }
    
    printEnvoyHelp();
}

void managePledgeCommand(char** splited_command, Realm* realm){
    if(strcmp(splited_command[1], "STATUS") == 0){
        if (splited_command[2] == NULL) {
            pledgeStatus(realm);
            return;
        }
        printPledgeHelp();
        return;
    }

    if(strcmp(splited_command[1], "RESPOND") == 0){
        if(splited_command[3] != NULL && splited_command[2] != NULL){
            if((strcmp(splited_command[3], "ACCEPT") == 0 || strcmp(splited_command[3], "REJECT") == 0) && splited_command[4] == NULL){
            if(!checkRealmExists(realm, splited_command[2])){
                print("The realm does not exist. Please review the name.\n");
                print("$ ");
                return;
            }
            if (alreadyAlly(splited_command[2], &realm->maester)) {
                print("This realm is not expecting a pledge respond. Btw, you are already an ally.\n");
                print("$ ");
                return; 
            }
            if (isAcceptedPledge(&realm->maester, splited_command[2]) || isRejectedPledge(&realm->maester, splited_command[2])) {
                print("You have already answered this petition, wait for a new pledge petition from this realm.\n");
                print("$ ");
                return; 
            }
            pledgeRespond(realm, splited_command[2], splited_command[3]);
            return;
            }
        } 
        printPledgeHelp();
        return;
    }

    if(splited_command[2] != NULL && splited_command[3] == NULL) {
        if(!checkRealmExists(realm, splited_command[1])){
            print("No such realm exists. The pledge is hereby withdrawn.\n");
            print("$ ");
            return;
        }
        if (alreadyAlly(splited_command[1], &realm->maester)) {
            print("You are already an ally of this realm.\n");
            print("$ ");
            return;
        }
        if (isPendingPledge(&realm->maester, splited_command[1])) {
            print("You have already sent a pledge to this realm. Please wait for their response.\n$ ");
            return; 
        }

        char* upper_realm = malloc(strlen(splited_command[1]) + 1);
        strcpy(upper_realm, splited_command[1]);
        toUpper(upper_realm);
        for (int i = 0; i < realm->maester.num_pending_pledges; i++) {
            if (realm->maester.pending_pledges[i].isAccepted == 0 && strcmp(realm->maester.pending_pledges[i].origin_realm_name, upper_realm) == 0) {
                print("You have a pending pledge request from this realm. Please respond to it first.\n$ ");
                ffree(upper_realm);
                return;
            }
        }
        ffree(upper_realm);

        toLowerCase(splited_command[2]);
        if (checkSigilFile(splited_command[2], &realm->maester) == -1) {
            print("The sigil file does not exist.\n$ ");
            return;
        }

        int envoy_id = assignMission(realm, 1, splited_command[1], splited_command[2]);
        if (envoy_id == NON_DISPONIBLE) {
            print("All envoys are occupied. Your command must wait.\n");
            print("$ ");
        } else if (envoy_id == CONNECTION_ERROR) {
            print("NETWORK ERROR: Default gateway is not available. Envoy cannot accomplish the mission.\n");
            print("$ ");
        } else {
            char* upper_realm = malloc(strlen(splited_command[1]) + 1);
            strcpy(upper_realm, splited_command[1]);
            toUpper(upper_realm);

            recordRequestedPledge(&realm->maester, upper_realm);
            free(upper_realm);
        }
        return;
    }
    
    printPledgeHelp();
}

void freeSplitedCommand(char*** splited_command){
    for(int i = 0; (*splited_command)[i] != NULL; i++){
        ffree((*splited_command)[i]);
    }
    ffree(*splited_command);
    *splited_command = NULL;
}

int executeCommand(char* command, Realm* realm){
    if(command == NULL || command[0] == ' '){
        print("Unknown command\n");
        print("$ ");
        return 0;
    }

    char** splited_command = NULL;

    toUpper(command);
    splitCommand(command, &splited_command);
    
    if(strcmp(splited_command[0], "LIST") == 0){
        if(splited_command[1] != NULL){
            manageListCommand(splited_command, realm);
        }else{
            printListHelp();
        }
        ffree(splited_command);
        ffree(command);
        return 0;
    }

    if(strcmp(splited_command[0], "PLEDGE") == 0){
        if(splited_command[1] != NULL){
            managePledgeCommand(splited_command, realm);
        }else{
            printPledgeHelp();
        }
        ffree(splited_command);
        ffree(command);
        return 0;
    }

    if(strcmp(splited_command[0], "START") == 0){
        if(splited_command[1] != NULL){
            manageStartCommand(splited_command, realm);
        }else{
            printStartHelp();
        }
        ffree(splited_command);
        ffree(command);
        return 0;
    }

    if(strcmp(splited_command[0], "ENVOY") == 0){
        if(splited_command[1] != NULL){
            manageEnvoyCommand(splited_command, realm);
        }else{
            printEnvoyHelp();
        }
        ffree(splited_command);
        ffree(command);
        return 0;
    }

    if(strcmp(splited_command[0], "EXIT") == 0 && splited_command[1] == NULL){
        ffree(splited_command);
        ffree(command);
        return 1;
    }

    print("Unknown command\n");
    print("$ ");
    ffree(splited_command);
    ffree(command);
    return 0;
}

void finishProgram(Realm* realm) {
    char* display_name = NULL; 
    setDefaultKingdomName(realm->maester.kingdom, &display_name);

    char* buffer = NULL;;
    asprintf(&buffer, "\nThe Maester of %s signs off. The ravens rest.\n", display_name);
    printFile(1, buffer);
    
    ffree(buffer);
    ffree(display_name);

    freeRealm(realm);
}

