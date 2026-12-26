#define _GNU_SOURCE
#include "trama.h"

void strcpy_withPadding(char* dest, char* org, int n_bytes) {
    int i = 0;

    while (i < n_bytes && org[i] != '\0') {
        dest[i] = org[i];
        i++;
    }

    while (i < n_bytes) {
        dest[i] = '$';
        i++;
    }
}

void completeOriginField(char* field, char* listening_ip, char* listening_port) {
    char origin[ORIGIN_SIZE];
    snprintf(origin, ORIGIN_SIZE, "%s:%s", listening_ip, listening_port);
    strcpy_withPadding(field, origin, ORIGIN_SIZE);
} 

//* Trama petició d'aliança
/*
▪ TYPE: 0x01
▪ ORIGIN: <IP:Port del regne origen de la petició (no del hop)>
▪ DESTINATION: <Nom del regne destí>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: <RealmName>&<SigilName>&<FileSize>&<MD5SUM>
*/
Trama buildTrama0x01(Realm* realm, char* realm_dest, char* sigil_name, char* md5sum, long filesize) {
    Trama trama_pledge;
    memset(&trama_pledge, 0, sizeof(Trama));

    //type
    trama_pledge.type = 0x01; 
    //origin
    completeOriginField(trama_pledge.origin, realm->maester.listening_ip, realm->maester.listening_port); 
    //destination
    strcpy_withPadding(trama_pledge.dest_kingdom, realm_dest, KINGDOM_SIZE);
    //data
    char data[DATA_SIZE]; 
    snprintf(data, DATA_SIZE, "%s&%s&%ld&%s", realm->maester.kingdom, sigil_name, filesize, md5sum);
    strcpy_withPadding(trama_pledge.data, data, DATA_SIZE); 

    //data length
    int len = strlen(data);
    trama_pledge.data_length[0] = (len >> 8) & 0xFF;
    trama_pledge.data_length[1] = len & 0xFF;

    return trama_pledge; 
}

//* Trama enviament de segell
/*
▪ TYPE: 0x02
▪ ORIGIN: <IP:Port del regne origen de la petició (no del hop)>
▪ DESTINATION: <Nom del regne destí>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: dades del fitxer
*/
Trama buildTrama0x02(Realm* realm, char* realm_dest, char* data, int bytes_read) {
    Trama trama_sigil;
    memset(&trama_sigil, 0, sizeof(Trama));

    //type
    trama_sigil.type = 0x02;
    //destination
    strcpy_withPadding(trama_sigil.dest_kingdom, realm_dest, KINGDOM_SIZE);
    //origin
    completeOriginField(trama_sigil.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //Dades
    for (int i = 0; i < bytes_read; i++) {
        trama_sigil.data[i] = data[i];
    }
    for (int i = bytes_read; i < DATA_SIZE; i++) {
        trama_sigil.data[i] = '$';
    }
    //Data length
    trama_sigil.data_length[0] = (bytes_read >> 8) & 0xFF;
    trama_sigil.data_length[1] = bytes_read & 0xFF;  

    return trama_sigil; 
}

//* Trama ACCEPT/REJECT ALIANÇA - Pledge Response
/*
▪ TYPE: 0x03
▪ ORIGIN: <IP:Port del regne origen, de qui contesta a la petició d’aliança>
▪ DESTINATION: <Nom del Regne que demana la aliança>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: <ACCEPT/REJECT>&<RealmName>
*/
Trama buildTrama0x03(Realm* realm, char* realm_dest, char* response) {
    Trama trama_pledgeResponse; 
    memset(&trama_pledgeResponse, 0, sizeof(Trama));
    //type
    trama_pledgeResponse.type = 0x03;
    //origin
    completeOriginField(trama_pledgeResponse.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //destination
    strcpy_withPadding(trama_pledgeResponse.dest_kingdom, realm_dest, KINGDOM_SIZE);
    //data
    char data[DATA_SIZE];
    snprintf(data, DATA_SIZE, "%s&%s", response, realm->maester.kingdom); 
    strcpy_withPadding(trama_pledgeResponse.data, data, DATA_SIZE);
    //data length
    int len = strlen(data);
    trama_pledgeResponse.data_length[0] = (len >> 8) & 0xFF;
    trama_pledgeResponse.data_length[1] = len & 0xFF;

    return trama_pledgeResponse;
}

//* Trama petició d'aliança
/*
▪ TYPE: 0x11
▪ ORIGIN: <IP:Port del regne origen de la petició (no del hop)>
▪ DESTINATION: <Nom del regne destí>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: <RealmName>
*/
Trama buildTrama0x11(Realm* realm, char* realm_dest) {
    Trama trama_products;
    memset(&trama_products, 0, sizeof(Trama));
    
    //type
    trama_products.type = 0x11; 
    //origin
    completeOriginField(trama_products.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //destino
    strcpy_withPadding(trama_products.dest_kingdom, realm_dest, KINGDOM_SIZE);
    //data
    strcpy_withPadding(trama_products.data, realm->maester.kingdom, DATA_SIZE);
    //data length
    int len = strlen(realm->maester.kingdom);
    trama_products.data_length[0] = (len >> 8) & 0xFF;
    trama_products.data_length[1] = len & 0xFF;

    return trama_products; 
}

//* Trama llista de productes
/*
TYPE: 0x12
▪ ORIGIN: <IP:Port del regne origen de la petició (no del hop)> 
▪ DESTINATION: <Nom del regne destí> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA: <FileName>&<FileSize>&<MD5SUM>
*/
Trama buildTrama0x12(Realm* realm, char* realm_desti, char* filename, long filesize, char* md5sum) {
    Trama trama_products; 
    memset(&trama_products, 0, sizeof(Trama));
    //type
    trama_products.type = 0x12; 
    //origin
    completeOriginField(trama_products.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //destination
    strcpy_withPadding(trama_products.dest_kingdom, realm_desti, KINGDOM_SIZE);
    //data    
    char data[DATA_SIZE];
    snprintf(data, DATA_SIZE, "%s&%ld&%s", filename, filesize, md5sum);
    strcpy_withPadding(trama_products.data, data, DATA_SIZE);
    //data length
    int len = strlen(data);
    trama_products.data_length[0] = (len >> 8) & 0xFF;
    trama_products.data_length[1] = len & 0xFF;

    return trama_products; 
}


//* Trama enviament de segell
/*
▪ TYPE: 0x13
▪ ORIGIN: <IP:Port del regne aliat>
▪ DESTINATION: <Nom del regne origen>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: daddes del fitxer
*/
Trama buildTrama0x13(Realm* realm, char* data, int bytes_read, char* realm_origen) {
    Trama trama_stock;
    memset(&trama_stock, 0, sizeof(Trama));

    //type
    trama_stock.type = 0x13;
    //destination

    char* upper_string = malloc(strlen(realm_origen) + 1);
    strcpy(upper_string, realm_origen);
    toUpper(upper_string);
    strcpy_withPadding(trama_stock.dest_kingdom, upper_string, KINGDOM_SIZE);
    free(upper_string);
    
    //origin
    completeOriginField(trama_stock.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //Dades
    for (int i = 0; i < bytes_read; i++) {
        trama_stock.data[i] = data[i];
    }

    for (int i = bytes_read; i < DATA_SIZE; i++) {
        trama_stock.data[i] = '$';
    }
    //Data length
    trama_stock.data_length[0] = (bytes_read >> 8) & 0xFF;
    trama_stock.data_length[1] = bytes_read & 0xFF;  

    return trama_stock; 
}


//* Trama llista de productes
/*
TYPE: 0x14
▪ ORIGIN: <IP:Port del regne origen> 
▪ DESTINATION: <Nom del regne destí> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA: <FileName>&<FileSize>&<MD5SUM>
*/
Trama buildTrama0x14(Realm* realm, char* realm_desti, char* filename, long filesize, char* md5sum) {
    Trama trama_products; 
    memset(&trama_products, 0, sizeof(Trama));
    
    //type
    trama_products.type = 0x14; 
    //origin
    completeOriginField(trama_products.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //destination
    strcpy_withPadding(trama_products.dest_kingdom, realm_desti, KINGDOM_SIZE);
    //data    
    char data[DATA_SIZE];
    snprintf(data, DATA_SIZE, "%s&%ld&%s", filename, filesize, md5sum);
    strcpy_withPadding(trama_products.data, data, DATA_SIZE);
    
    //data length
    int len = strlen(data);
    trama_products.data_length[0] = (len >> 8) & 0xFF;
    trama_products.data_length[1] = len & 0xFF;

    return trama_products; 
}


/*
▪ TYPE: 0x15
▪ ORIGIN: <IP:Port del regne aliat>
▪ DESTINATION: <Nom del regne destí>
▪ DATA_LENGTH: Llargària de les dades.
▪ DATA: daddes del fitxer
*/
Trama buildTrama0x15(Realm* realm, char* realm_dest, char* data, int bytes_read) {
    Trama trama_stock;
    memset(&trama_stock, 0, sizeof(Trama));

    //type
    trama_stock.type = 0x15;
    //destination
    strcpy_withPadding(trama_stock.dest_kingdom, realm_dest, KINGDOM_SIZE);
    //origin
    completeOriginField(trama_stock.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //Dades
    //Dades
    for (int i = 0; i < bytes_read; i++) {
        trama_stock.data[i] = data[i];
    }
    for (int i = bytes_read; i < DATA_SIZE; i++) {
        trama_stock.data[i] = '$';
    }
    //Data length
    trama_stock.data_length[0] = (bytes_read >> 8) & 0xFF;
    trama_stock.data_length[1] = bytes_read & 0xFF;  

    return trama_stock; 
}


//* Trama regne desconegut
/*
▪ TYPE: 0x21 
▪ ORIGIN: <IP:Port del node intermedi que detecta l’error> 
▪ DESTINATION: <Nom del regne origen de la petició> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA:  UNKNOWN_REALM&<RealmName>
*/
Trama buildTrama0x21(Realm* realm, char* realm_desti, char* nom_regne_desconegut) {
    Trama trama_unknown; 
    memset(&trama_unknown, 0, sizeof(Trama));

    //type
    trama_unknown.type = 0x21; 
    //origin
    completeOriginField(trama_unknown.origin, realm->maester.listening_ip, realm->maester.listening_port);
    //destination
    strcpy_withPadding(trama_unknown.dest_kingdom, realm_desti, KINGDOM_SIZE);
    //data: UNKNOWN_REALM&<RealmName>
    char buffer_data[DATA_SIZE];
    memset(buffer_data, 0, DATA_SIZE);
    char* upper = malloc(strlen(nom_regne_desconegut) + 1);
    strcpy(upper, nom_regne_desconegut);
    toUpper(upper);
    snprintf(buffer_data, DATA_SIZE, "UNKNOWN_REALM&%s", upper);
    strcpy_withPadding(trama_unknown.data, buffer_data, DATA_SIZE);
    ffree(upper);

    //data length
    int len = strlen(buffer_data);
    trama_unknown.data_length[0] = (len >> 8) & 0xFF;
    trama_unknown.data_length[1] = len & 0xFF;

    return trama_unknown; 
}


//* Trama regne no autoritzat
/*
▪ TYPE: 0x25 
▪ ORIGIN: <IP:Port del receptor> 
▪ DESTINATION: <Nom del regne origen> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA: AUTH&<RealmName>
*/
Trama buildTrama0x25(Realm* realm, char* realm_desti) {
    Trama noAuth; 
    memset(&noAuth, 0, sizeof(Trama));

    //type
    noAuth.type = 0x25; 
    //origin
    completeOriginField(noAuth.origin, realm->maester.listening_ip, realm->maester.listening_port); 
    //destination
    strcpy_withPadding(noAuth.dest_kingdom, realm_desti, KINGDOM_SIZE);
    //dataa
    char* msg = NULL;
    asprintf(&msg, "AUTH&%s", realm->maester.kingdom);
    strcpy_withPadding(noAuth.data, msg, DATA_SIZE);
    
    //data length
    int len = strlen(msg);
    noAuth.data_length[0] = (len >> 8) & 0xFF;
    noAuth.data_length[1] = len & 0xFF;

    ffree(msg);
    return noAuth; 
}


//* Trama desconnexió maester
/*
▪ TYPE: 0x27 
▪ ORIGIN: <IP:Port del regne que es tanca> 
▪ DESTINATION: <Nom del regne aliat> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA: DISCONNECT
*/
Trama buildTrama0x27(Realm* realm, char* realm_desti) {
    Trama trama_disconnect; 
    memset(&trama_disconnect, 0, sizeof(Trama));

    //type
    trama_disconnect.type = 0x27; 
    //origin
    completeOriginField(trama_disconnect.origin, realm->maester.listening_ip, realm->maester.listening_port); 
    //destination
    strcpy_withPadding(trama_disconnect.dest_kingdom, realm_desti, KINGDOM_SIZE);
    //data
    char* msg = "DISCONNECT";
    strcpy_withPadding(trama_disconnect.data, msg, DATA_SIZE);
    //data length
    int len = strlen(msg);
    trama_disconnect.data_length[0] = (len >> 8) & 0xFF;
    trama_disconnect.data_length[1] = len & 0xFF;

    return trama_disconnect; 
}


//* Trama ACK-FITXER
//? No entiendo el caso KO.
/*
Trama OK connexió. Indicant que pot començar a enviar l’arxiu.
▪ TYPE: 0x31
▪ ORIGIN: Buit
▪ DESTINATION: Buit
▪ DATA_LENGTH: 2
▪ DATA: OK&<RealmName>
*/
Trama buildTrama0x31(Realm* realm) {
    Trama trama_ack;
    memset(&trama_ack, 0, sizeof(Trama));

    //type
    trama_ack.type = 0x31; 
    //origin
    strcpy_withPadding(trama_ack.origin, "", ORIGIN_SIZE);
    //destination
    strcpy_withPadding(trama_ack.dest_kingdom, "", KINGDOM_SIZE);
    //data
    char data[DATA_SIZE];
    strcpy(data, "OK&");
    strcat(data, realm->maester.kingdom); 
    strcpy_withPadding(trama_ack.data, data, DATA_SIZE); 
    //data length
    int len = strlen(data);
    trama_ack.data_length[0] = (len >> 8) & 0xFF;
    trama_ack.data_length[1] = len & 0xFF;

    return trama_ack; 
}


//* Trama ACK-MD5SUM
/*
▪ TYPE: 0x32
▪ ORIGIN: Buit
▪ DESTINATION: Buit
▪ DATA_LENGTH: Llargaria
▪ DATA: CHECK_OK&<RealmName> || CHECK_KO&<RealmName>
*/
Trama buildTrama0x32(Realm* realm, int check_ok) {
    Trama trama_ack;
    memset(&trama_ack, 0, sizeof(Trama));

    //type
    trama_ack.type = 0x32; 
    //origin
    strcpy_withPadding(trama_ack.origin, "", ORIGIN_SIZE);
    //destination
    strcpy_withPadding(trama_ack.dest_kingdom, "", KINGDOM_SIZE); 
    //data
    char data[DATA_SIZE];
    if (check_ok) {
        strcpy(data, "CHECK_OK&");
    } else {
        strcpy(data, "CHECK_KO&");
    }
    strcat(data, realm->maester.kingdom); 
    strcpy_withPadding(trama_ack.data, data, DATA_SIZE);
    
    //data length
    int len = strlen(data);
    trama_ack.data_length[0] = (len >> 8) & 0xFF;
    trama_ack.data_length[1] = len & 0xFF;

    return trama_ack; 
}


//* Trama NACK
/*
TYPE: 0x69
▪ ORIGIN: Buit
▪ DESTINATION: Buit
▪ DATA_LENGTH: 0.
▪ DATA: RealmName.
*/
Trama buildTrama0x69(char* realm_sending_nack) {
    Trama trama_nack;
    memset(&trama_nack, 0, sizeof(Trama));

    trama_nack.type = 0x69;

    strcpy_withPadding(trama_nack.origin, "", ORIGIN_SIZE);
    strcpy_withPadding(trama_nack.dest_kingdom, "", KINGDOM_SIZE);

    strcpy_withPadding(trama_nack.data, realm_sending_nack, DATA_SIZE);

    int len = strlen(realm_sending_nack);
    trama_nack.data_length[0] = (len >> 8) & 0xFF;
    trama_nack.data_length[1] = len & 0xFF;

    return trama_nack;
}

/*
RESPOSTA A COMANDA – MAESTER 
Maester B → Maester A 
Quan el regne aliat processa la comanda rebuda, respon amb l’estat: 
▪ TYPE: 0x16 
▪ ORIGIN: <IP:Port del regne aliat> 
▪ DESTINATION: <Nom del regne origen> 
▪ DATA_LENGTH: Llargària de les dades. 
▪ DATA: OK o REJECT&<reason> 
Exemple de reason: 
• OUT_OF_STOCK si no hi ha prou quantitat d’algun producte. 
• UNKNOWN_PRODUCT si no existeix al catàleg.
*/
Trama buildTrama0x16(Realm* realm, char* realm_dest, int outcome) {
    Trama trama_resp_cmd;

    memset(&trama_resp_cmd, 0, sizeof(Trama));

    trama_resp_cmd.type = 0x16; 

    completeOriginField(trama_resp_cmd.origin, realm->maester.listening_ip, realm->maester.listening_port); 

    strcpy_withPadding(trama_resp_cmd.dest_kingdom, realm_dest, KINGDOM_SIZE);
    
    char data[DATA_SIZE];
    if (outcome == 1) {
        strcpy(data, "OK");
    } else if ( outcome == -1) {
        strcpy(data, "REJECT&UNKNOWN_PRODUCT");
    } else if ( outcome == 0) {
        strcpy(data, "REJECT&OUT_OF_STOCK");
    }
    
    strcpy_withPadding(trama_resp_cmd.data, data, DATA_SIZE);

    int len = strlen(data);
    trama_resp_cmd.data_length[0] = (len >> 8) & 0xFF;
    trama_resp_cmd.data_length[1] = len & 0xFF;

    return trama_resp_cmd;
}