#include "ui/commands.h"
#include "ui/userInterface.h"
#include "utils/utilities.h"
#include "config/configRealm.h"
#include "network/envoy.h"
#include "network/network.h"
#include <signal.h>
#include <pthread.h>


void exitProgram(__attribute__((unused)) int signum) {
    signal(SIGTERM, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    quit = 1;
    close(0);   //unlock del parsefile
}


int main(int argc, char* argv[]){
    if(argc != 3){
        printFile(2, "Use: Maester <config.dat> <stock.db>\n");
        return 1;
    }

    for (int i = 1; i <= 64; i++) {
        if (i != SIGKILL && i != SIGSTOP && i != SIGCHLD) {
            signal(i, SIG_IGN);
        }
    }

    signal(SIGTERM, exitProgram);
    if (signal(SIGINT, exitProgram) == SIG_ERR) {
        print("Error configurando SIGINT\n");
        return 1;
    }

    quit = 0; 
    
    Realm realm = configRealm(argv[1], argv[2]);
    
    char* buffer;
    char* realm_name_display;
    setDefaultKingdomName(realm.maester.kingdom, &realm_name_display);
    asprintf(&buffer, "\nMaester of %s initialized. The board is set.\n$ ", realm_name_display);
    printFile(1, buffer);
    ffree(buffer);
    ffree(realm_name_display);

    initEnvoys(&realm);

    pthread_t id_listener;
    if (pthread_create(&id_listener, NULL, listenerThread, (void*)&realm) != 0) {
        print("Listener thread creation failed\n");
        return 1;
    }

    pthread_t id_envoy;
    if (pthread_create(&id_envoy, NULL, envoyListenerThread, (void*)&realm) != 0) {
        print("Envoy manager thread creation failed\n");
        return 1;
    }

    pthread_t id_command;
    if (pthread_create(&id_command, NULL, commandLoopThread, (void*)&realm) != 0) {
        print("Command thread creation failed\n");
        return 1;
    }

    pthread_join(id_command, NULL);
    killEnvoys(&realm);
    pthread_join(id_listener, NULL);
    pthread_cancel(id_envoy);
    pthread_join(id_envoy, NULL);
    sendDisconnect(&realm);
    finishProgram(&realm);
    return 0;
}