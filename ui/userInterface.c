#include "userInterface.h"

char* scanCommand(){
    char* str = NULL;
    parseFile(0, &str, '\n');
    return str;
}

void printListHelp(){
    print("The command is incorrect, available functions:\n");
    print("\tLIST REALMS\n");
    print("\tLIST PRODUCTS\n");
    print("\tLIST PRODUCTS <REALM>\n");
    print("\n");
    print("$ ");
}

void printStartHelp(){
    print("The command is incorrect, available functions:\n");
    print("\tSTART TRADE <REALM>\n");
    print("\n");
    print("$ ");
}

void printEnvoyHelp(){
    print("The command is incorrect, available functions:\n");
    print("\tENVOY STATUS\n");
    print("\n");
    print("$ ");
}

void printPledgeHelp(){
    print("The command is incorrect, available functions:\n");
    print("\tPLEDGE <REALM> <sigil.jpg>\n");
    print("\tPLEDGE RESPOND <REALM> ACCEPT / REJECT\n");
    print("\tPLEDGE STATUS\n");
    print("\n");
    print("$ ");
}    






