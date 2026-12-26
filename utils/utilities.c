#include "utilities.h"
#include <errno.h>

pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;
volatile int quit = 0;

void print(char* string){
    pthread_mutex_lock(&print_mutex);
    write(1, string, strlen(string));
    pthread_mutex_unlock(&print_mutex);
}

void printFile(int fd, char* x) {
    pthread_mutex_lock(&print_mutex);
    write(fd, x, strlen(x));
    pthread_mutex_unlock(&print_mutex);
}

void initMutex(pthread_mutex_t* mutex) {
    pthread_mutex_init(mutex, NULL);
}

void destroyMutex(pthread_mutex_t* mutex) {
    pthread_mutex_destroy(mutex);
}

void ffree(void *ptr) {
    if (ptr != NULL) {
        free(ptr);
        ptr = NULL;
    }
}

void* smalloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        printFile(2, "Error malloc\n");
    }
    return ptr;
}

void srealloc(void **ptr, size_t new_size) {
    void *tmp = realloc(*ptr, new_size);
    if (tmp == NULL) {
        printFile(2, "Error realloc\n");
    } else {
        *ptr = tmp;
    }
}

int parseFile(int fd_file, char** str_desti, char separator) { 
    int n; 
    char character; 
    int error = 0, end_parse = 0, end_file = 0; 

    char* temp = NULL; 
    int length = 0; 


    *str_desti = (char*) malloc (1*sizeof(char));
    length++;  

    if (*str_desti == NULL) {
        printFile(2, "Error malloc\n");
       error = 1; 
    } else {
        fd_set readfds;
        do {
            if (quit) {
                error = 1; 
                break;
            }

            struct timeval tv;
            tv.tv_sec = 0;     
            tv.tv_usec = 500000;

            FD_ZERO(&readfds);
            FD_SET(fd_file, &readfds);

            int res = select(fd_file+1, &readfds, NULL, NULL, &tv);
            if (quit || res < 0 ) {
                error = 1; 
                break; 
            }

            if (res > 0) {
                n = read(fd_file, &character, 1);
                if (n < 0 || quit) {
                    error = 1; 
                    break;
                } else if (n == 0) {
                    end_file = 1; 
                } else {
                    if (character != separator) {
                        length++;
                        temp = realloc(*str_desti, (length) * sizeof(char)); 
                        if (temp == NULL) {
                            error = 1; 
                        } else {
                            *str_desti = temp;
                            (*str_desti)[length - 2] = character; 
                            (*str_desti)[length - 1] = '\0';
                        }
                    } else {
                        end_parse = 1; 
                    }
                }
            }            
        } while (!end_parse && !error && !end_file); 
    }

    if (error || length == 1) {
        free(*str_desti);
        *str_desti = NULL; 
    } 
    return end_file;
}

void toLowerCase(char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'A' && str[i] <= 'Z') {
            str[i] += 32;
        }
    }
}

void setDefaultKingdomName(char* str, char** display_str) {
    *display_str = malloc(strlen(str) + 1);
    strcpy(*display_str, str);
    toLowerCase(*display_str);
    (*display_str)[0] = (*display_str)[0] - 32;
}

void toUpper(char* string) {
    if (string != NULL) {
        for (int i = 0; string[i] != '\0'; i++) {
            if (string[i] >= 'a' && string[i] <= 'z') {
                string[i] = string[i] - 32;
            }
        }
    }
}

int validNumberInput(char num[], int max, int min) {
    for (size_t i = 0; i < strlen(num); i++) {
        if (num[i] < '0' || num[i] > '9') {
            return 0;
        }
    }
    return (atoi(num)<=max && atoi(num)>=min);
}

void intToString(int num, char** str) {
    int len = snprintf(NULL, 0, "%d", num); 
    *str = malloc(len + 1);
    if (*str == NULL) {
        perror("malloc failed");
        return;
    }
    sprintf(*str, "%d", num);
}


char* getFilePath(char* filename, char* user_dir) {
    char* filepath = NULL;
    asprintf(&filepath, "%s%s", user_dir, filename);
    return filepath;
}


int readUntil(char* origin, char separator, char** destiny, int initial_pos) {
    int length = 1; 
    char* temp = NULL; 

    *destiny = malloc(length);
    if (*destiny == NULL) {
        print("Error allocating memory\n");
        ffree(*destiny);
        return -1;
    }

    int i = initial_pos;

    while (origin[i] != separator && origin[i] != '\0') {
        length++;
        temp = realloc(*destiny, length);
        if (temp == NULL) {
            ffree(*destiny);
            *destiny = NULL;
            print("Error reallocating memory\n");
            return -1;
        }

        *destiny = temp;
        (*destiny)[length - 2] = origin[i];  
        (*destiny)[length - 1] = '\0';
        
        i++;
    }

    i++;
    return i;
}

int getCmdStatus(Realm* realm) {
    int mission = 0; 
    pthread_mutex_lock(&realm->maester.pledge_mutex);
    //mission = realm->maester.cmd_status;
    pthread_mutex_unlock(&realm->maester.pledge_mutex);
    return mission; 
}

void changeCmdStatus(Realm* realm) {
    pthread_mutex_lock(&realm->maester.pledge_mutex);
    //realm->maester.cmd_status = mission;
    pthread_mutex_unlock(&realm->maester.pledge_mutex);
}

int onMission(Realm* realm) {
    int mission = 1; 
    pthread_mutex_lock(&realm->maester.pledge_mutex);
    //mission = realm->maester.cmd_status; 
    pthread_mutex_unlock(&realm->maester.pledge_mutex);

    if (mission > 0) {
        return 1;
    }
    return 0; 
}

int alreadyAlly(char* realm_name, Maester* maester) {
    pthread_mutex_lock(&maester->pledge_mutex);
    int ally = 0;

    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);

    for (int i = 0; i < maester->num_routes; i++) {
        if (strcmp(maester->routes[i].kingdom, upper_realm_name) == 0 && maester->routes[i].aliat == 1) {
            ally = 1;
            break;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    ffree(upper_realm_name);
    return ally;    
}





