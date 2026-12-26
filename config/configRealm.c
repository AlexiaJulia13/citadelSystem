#include "configRealm.h"
#include <sys/stat.h> //Per executar el mkdir i donar-li permisos


void remove_barraR(char *s) {
    int len = strlen(s);
    if (len > 0 && s[len - 1] == '\r'){
         s[len - 1] = '\0'; 
    }
}

void remove_ampersand(char *s) {
    int i, j = 0;
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] != '&') {
            s[j++] = s[i];
        }
    }
    s[j] = '\0';
}

void createDirectory(char* path) {
    // Donem els permisos de la carpeta ignorant el umask de 
    // El "+1" es posa per ignorar el primer caracter path="/Cole" (path+1)="Cole"
    if (mkdir(path + 1, 0777) != -1) {
        //S'ha creat correctament
    } else {
        //La creació del directori ha fallat
    }
}

void configMaester(char* configFile, Realm* realm){
    int fd_file;
    int finish = 0;
    char* kingdom_str = NULL;
    char* user_dir_str = NULL;
    char* num_envoys_str = NULL;
    char* listening_ip_str = NULL;
    char* listening_port_str = NULL;
    char* final_delimiter_str = NULL;
    
    Route routeAux;
    Route* routes = NULL;
    int num_routes = 0;

    fd_file = open(configFile, O_RDONLY);
    if (fd_file < 0) {
        printFile(2, "Error opening the maester file.\n");
    } else {
        finish = 0;

        parseFile(fd_file, &kingdom_str, '\n');
        remove_barraR(kingdom_str);
        remove_ampersand(kingdom_str);
        toUpper(kingdom_str); //lo pongo en mayusculas para que siempre este en mayusculas en memoria.
        realm->maester.kingdom = kingdom_str;

        parseFile(fd_file, &user_dir_str, '\n');
        remove_barraR(user_dir_str);
        toLowerCase(user_dir_str); //lo pongo en minusculas para que siempre este en minusculas en memoria.
        realm->maester.user_dir = user_dir_str;

        parseFile(fd_file, &num_envoys_str, '\n');
        realm->maester.num_envoys = atoi(num_envoys_str);
        ffree(num_envoys_str);

        realm->maester.envoys = (Envoy*) malloc(realm->maester.num_envoys * sizeof(Envoy));
        
        if (realm->maester.envoys == NULL) {
            printFile(2, "Malloc error\n");
        } else {
            for (int i = 0; i < realm->maester.num_envoys; i++) {
                realm->maester.envoys[i].id = i;
                realm->maester.envoys[i].pid = 0;
                realm->maester.envoys[i].ocupat = 0;
                realm->maester.envoys[i].mission_type = 0;
                realm->maester.envoys[i].realm_target = NULL;
                realm->maester.envoys[i].fd_to_fill = -1;
                realm->maester.envoys[i].list_info = (PendingList*) malloc(sizeof(PendingList));
                if (realm->maester.envoys[i].list_info == NULL) {
                    printFile(2, "Malloc error\n");
                } else {
                    realm->maester.envoys[i].list_info->filename = NULL;
                    realm->maester.envoys[i].list_info->md5sum = NULL;
                    realm->maester.envoys[i].list_info->fileSize = 0;
                    realm->maester.envoys[i].list_info->current_fileSize = 0;
                }
            }
        }
        realm->maester.envoy_mission_sems = (semaphore*) malloc(sizeof(semaphore) * realm->maester.num_envoys);

        parseFile(fd_file, &listening_ip_str, '\n');
        remove_barraR(listening_ip_str);
        realm->maester.listening_ip = listening_ip_str;

        parseFile(fd_file, &listening_port_str, '\n');
        remove_barraR(listening_port_str);
        realm->maester.listening_port = listening_port_str;

        parseFile(fd_file, &final_delimiter_str, '\n'); 
        ffree(final_delimiter_str); 

        pthread_mutex_init(&realm->maester.pledge_mutex, NULL);
        pthread_mutex_init(&realm->maester.envoy_mutex, NULL);
        pthread_mutex_init(&realm->maester.shoppingLists_mutex, NULL);
        pthread_mutex_init(&realm->maester.inventory_mutex, NULL);
        
        realm->maester.in_trade_mode = 0;

        char* route_kingdom_str = NULL;
        char* route_ip_str = NULL;
        char* route_port_str = NULL;

        while (!finish) { 
            finish = parseFile(fd_file, &route_kingdom_str, ' ');
            remove_barraR(route_kingdom_str);
            remove_ampersand(route_kingdom_str);
            toUpper(route_kingdom_str); //lo pongo en mayusculas para que siempre este en mayusculas en memoria.
            routeAux.kingdom = route_kingdom_str;
            
            finish = parseFile(fd_file, &route_ip_str, ' ');
            remove_barraR(route_ip_str);
            routeAux.ip = route_ip_str;
            
            finish = parseFile(fd_file, &route_port_str, '\n');
            remove_barraR(route_port_str);
            routeAux.port = route_port_str;
            routeAux.aliat = 0;
            routeAux.list_products_done = 0;

            srealloc((void**) &routes, (num_routes + 1) * sizeof(Route));
            if (routes == NULL) {
                ffree(routeAux.kingdom);
                ffree(routeAux.ip);
                close(fd_file);
                break;
            }
            routes[num_routes] = routeAux;
            num_routes++;
        }
        realm->maester.num_routes = num_routes;
        realm->maester.routes = routes;

        realm->maester.num_requested_pledges = 0;
        realm->maester.requested_pledges = NULL;

        realm->maester.num_pending_pledges = 0;
        realm->maester.pending_pledges = NULL;

        realm->maester.num_shopping_lists = 0;
        realm->maester.received_lists = NULL;  

        close(fd_file);
        createDirectory(realm->maester.user_dir);

        // Per evitar problemes amb el path de l'usuari i el caracter '/'
        char* dir_aux = (char*)malloc(strlen(realm->maester.user_dir));
        strcpy(dir_aux, realm->maester.user_dir + 1);
        ffree(realm->maester.user_dir);        
        realm->maester.user_dir = dir_aux;
    }
}

Realm configRealm(char* configFile, char* Stockfile){
    Realm realm;
    configMaester(configFile, &realm);
    realm.inventory = readInventory(Stockfile);
    return realm;
}

void freePendingList(Envoy* envoy) {
    if (envoy->list_info != NULL) {
        ffree(envoy->list_info->filename);
        ffree(envoy->list_info->md5sum);
    }
    ffree(envoy->list_info);
}

void freePendingPledges(Maester* maester) {
    if (maester->pending_pledges != NULL) {
        for (int i = 0; i < maester->num_pending_pledges; i++) {
            ffree(maester->pending_pledges[i].origin_realm_name);
            ffree(maester->pending_pledges[i].origin_ip_port);
            ffree(maester->pending_pledges[i].sigil_name);
            ffree(maester->pending_pledges[i].md5sum);
        }
        ffree(maester->pending_pledges);
        maester->pending_pledges = NULL;
    }
}

void freeReceivedShoppingLists(Maester* maester) {
    if (maester->received_lists != NULL) {
        for (int i = 0; i < maester->num_shopping_lists; i++) {
            ffree(maester->received_lists[i].filename);
            ffree(maester->received_lists[i].md5sum);
        }
        ffree(maester->received_lists);
        maester->received_lists = NULL;
    }
}

void freeRequestedPledges(Maester* maester) {
    if (maester->requested_pledges != NULL) {
        for (int i = 0; i < maester->num_requested_pledges; i++) {
            ffree(maester->requested_pledges[i].dest_realm_name);
        }
        ffree(maester->requested_pledges);
        maester->requested_pledges = NULL;
        maester->num_requested_pledges = 0;
    }
}

void freeMaesterResources(Maester* maester) {
    
    pthread_mutex_lock(&maester->pledge_mutex);
    freePendingPledges(maester);
    freeRequestedPledges(maester);
    freeReceivedShoppingLists(maester);
    pthread_mutex_unlock(&maester->pledge_mutex);    

    pthread_mutex_lock(&maester->envoy_mutex);
    if (maester->envoys != NULL) {
        for (int i=0; i < maester->num_envoys; i++) {
            freePendingList(&maester->envoys[i]);

            SEM_destructor(&maester->envoy_mission_sems[i]);
            close(maester->envoys[i].fd_to_fill);
            ffree(maester->envoys[i].realm_target);
        }
        ffree(maester->envoys);
        ffree(maester->envoy_mission_sems);
    }
    pthread_mutex_unlock(&maester->envoy_mutex);

    close(maester->fd_read);

    pthread_mutex_destroy(&maester->pledge_mutex);
    pthread_mutex_destroy(&maester->envoy_mutex);
    pthread_mutex_destroy(&maester->shoppingLists_mutex);
    pthread_mutex_destroy(&maester->inventory_mutex); 
}

void freeMaester(Maester* maester){
    ffree(maester->kingdom);
    ffree(maester->user_dir);
    ffree(maester->listening_ip);
    ffree(maester->listening_port);
    
    for(int i = 0; i < maester->num_routes; i++){
        ffree(maester->routes[i].kingdom);
        ffree(maester->routes[i].ip);
        ffree(maester->routes[i].port);
    }
    ffree(maester->routes);
    freeMaesterResources(maester);
}

void freeRealm(Realm* realm){
    freeMaester(&realm->maester);
    freeInventory(&realm->inventory);
}

void removeItemsFromInventary(char* file_name) {
    int fd_file = open(file_name, O_RDONLY);
    if (fd_file < 0) {
        print("Error opening shoppingList file\n");
        return;
    }
}
