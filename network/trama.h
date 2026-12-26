#ifndef _TRAMA_H_
#define _TRAMA_H_

#include "../globals.h"
#include "../utils/utilities.h"

#define TRAMA_SIZE 320
#define DATA_SIZE 275
#define ORIGIN_SIZE 20
#define KINGDOM_SIZE 20

typedef struct {
    char type; 
    char origin[20]; 
    char dest_kingdom[20];
    char data_length[2]; 
    char data[DATA_SIZE];
    char checksum[2];
} Trama;

typedef char TransmissionBuffer[TRAMA_SIZE];

Trama buildTrama0x01(Realm* realm, char* realm_dest, char* sigil_name, char* md5sum, long filesize);
Trama buildTrama0x02(Realm* realm, char* realm_dest, char* data, int bytes_read);
Trama buildTrama0x03(Realm* realm, char* realm_dest, char* response);

Trama buildTrama0x11(Realm* realm, char* realm_desti);
Trama buildTrama0x12(Realm* realm, char* realm_desti, char* filename, long filesize, char* md5sum);
Trama buildTrama0x13(Realm* realm, char* data, int bytes_read, char* realm_origen);

Trama buildTrama0x14(Realm* realm, char* realm_desti, char* filename, long filesize, char* md5sum);
Trama buildTrama0x15(Realm* realm, char* realm_dest, char* data, int bytes_read);

Trama buildTrama0x21(Realm* realm, char* realm_desti, char* nom_regne_desconegut);
Trama buildTrama0x25(Realm* realm, char* realm_desti);
Trama buildTrama0x27(Realm* realm, char* realm_desti);

Trama buildTrama0x31(Realm* realm);
Trama buildTrama0x32(Realm* realm, int check_ok);
Trama buildTrama0x16(Realm* realm, char* realm_dest, int outcome);

Trama buildTrama0x69(char* realm_sending_nack);

#endif 