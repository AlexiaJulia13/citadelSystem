#ifndef _UTILITIES_H_
#define _UTILITIES_H_

#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "semaphore.h"
#include "../globals.h"


extern volatile int quit;

void print(char* string); 
void printFile(int fd, char* x);

void ffree(void *ptr);

void* smalloc(size_t size);

void srealloc(void **ptr, size_t new_size);

int parseFile(int fd_file, char** str_desti, char separator);

void toLowerCase(char* str);

void setDefaultKingdomName(char* str, char** display_str);

void toUpper(char* string);

int validNumberInput(char num[], int max, int min);

void intToString(int num, char** str);

char* getFilePath(char* filename, char* user_dir);

int readUntil(char* origin, char separator, char** destiny, int initial_pos);

int alreadyAlly(char* realm_name, Maester* maester);

int getCmdStatus(Realm* realm);
void changeCmdStatus(Realm* realm);
int onMission(Realm* realm);

#endif