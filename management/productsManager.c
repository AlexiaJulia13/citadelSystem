#include "productsManager.h"


int addStockListInfo(Maester* maester, int envoy_id, char* filename, char* md5sum, char* fileSize) {
    PendingList* list_info = maester->envoys[envoy_id].list_info;
    if (list_info == NULL) {
        return -1;
    }

    ffree(list_info->filename);
    ffree(list_info->md5sum);
    list_info->filename = NULL; 
    list_info->md5sum = NULL; 

    list_info->filename = malloc(strlen(filename) + 1);
    list_info->md5sum = malloc(strlen(md5sum) + 1);

    if (!list_info->filename || !list_info->md5sum) {
        ffree(list_info->filename);
        ffree(list_info->md5sum);
        list_info->filename = NULL; 
        list_info->md5sum = NULL; 
        return -1;
    }

    strcpy(list_info->filename, filename);
    strcpy(list_info->md5sum, md5sum);
    
    list_info->fileSize = atoi(fileSize);
    list_info->current_fileSize = 0;

    return 0;
}

//return 0 si todo bien, return -1 si hay error de malloc, realloc, etc.
//TODO: comprovar reallocs.
int addShoppingListInfo(Maester* maester, char* filename, char* md5sum, long fileSize) {
    char *new_filename = NULL, *new_md5sum = NULL;
    int idx, existing_idx; 
    
    pthread_mutex_lock(&maester->shoppingLists_mutex);
    
    // Check if this filename already exists and reuse it
    existing_idx = -1;
    for (int i = 0; i < maester->num_shopping_lists; i++) {
        if (strcmp(maester->received_lists[i].filename, filename) == 0) {
            existing_idx = i;
            break;
        }
    }
    
    if (existing_idx != -1) {
        // Reuse existing entry: reset it with new values
        ffree(maester->received_lists[existing_idx].md5sum);
        
        new_md5sum = malloc((strlen(md5sum) + 1) * sizeof(char));
        if (new_md5sum == NULL) {
            pthread_mutex_unlock(&maester->shoppingLists_mutex);
            return -1;
        }
        strcpy(new_md5sum, md5sum);
        
        maester->received_lists[existing_idx].md5sum = new_md5sum;
        maester->received_lists[existing_idx].fileSize = fileSize;
        maester->received_lists[existing_idx].current_fileSize = 0;
        
        pthread_mutex_unlock(&maester->shoppingLists_mutex);
        return 0;
    }
    
    new_filename = malloc((strlen(filename) + 1) * sizeof(char));
    if (new_filename == NULL) {
        pthread_mutex_unlock(&maester->shoppingLists_mutex);
        return -1;
    }
    strcpy(new_filename, filename);

    new_md5sum = malloc((strlen(md5sum) + 1) * sizeof(char));
    if (new_md5sum == NULL) {
        ffree(new_filename);
        pthread_mutex_unlock(&maester->shoppingLists_mutex);
        return -1;
    }
    strcpy(new_md5sum, md5sum);

    PendingList* temp = realloc(maester->received_lists, (maester->num_shopping_lists + 1) * sizeof(PendingList));
    
    if (temp == NULL) {
        pthread_mutex_unlock(&maester->shoppingLists_mutex);
        ffree(new_filename);
        ffree(new_md5sum);
        return -1;
    }

    maester->received_lists = temp;
    
    idx = maester->num_shopping_lists;
    maester->received_lists[idx].filename = new_filename;
    maester->received_lists[idx].md5sum = new_md5sum;
    maester->received_lists[idx].fileSize = fileSize;
    maester->received_lists[idx].current_fileSize = 0;

    maester->num_shopping_lists++;

    //printf("Afegida nova llista de la compra rebuda\n");
    
    pthread_mutex_unlock(&maester->shoppingLists_mutex);
    return 0; 
}

//copia de valores actuales de la shopping list
//devuelve 0 si la encuentra, -1 si no
int getShoppingListInfo(Maester* maester, char* filename, PendingList* snap) {
    pthread_mutex_lock(&maester->shoppingLists_mutex);
    int res = -1;
    for (int i = 0; i < maester->num_shopping_lists; i++) {
        if (strcmp(maester->received_lists[i].filename, filename) == 0) {
            snap->current_fileSize = maester->received_lists[i].current_fileSize;
            snap->fileSize         = maester->received_lists[i].fileSize;
            snap->md5sum = malloc((strlen(maester->received_lists[i].md5sum) + 1) * sizeof(char));
            if (snap->md5sum == NULL) {
                res = -1;
                break;
            }
            strcpy(snap->md5sum, maester->received_lists[i].md5sum);
            snap->filename = malloc((strlen(maester->received_lists[i].filename) + 1) * sizeof(char));
            if (snap->filename == NULL) {
                ffree(snap->md5sum);
                res = -1;
                break;
            }
            strcpy(snap->filename, maester->received_lists[i].filename);
            res = 0;
            break;
        }
    }
    pthread_mutex_unlock(&maester->shoppingLists_mutex);
    return res;
}


void updateShoppingListSize(Maester* maester, char* filename, long current_fileSize) {
    pthread_mutex_lock(&maester->shoppingLists_mutex);

    for (int i = 0; i < maester->num_shopping_lists; i++) {
        if (strcmp(maester->received_lists[i].filename, filename) == 0) {
            maester->received_lists[i].current_fileSize = current_fileSize;
            break;
        }
    }
    pthread_mutex_unlock(&maester->shoppingLists_mutex);
}


void removeShoppingListInfo(Maester* maester, char* filename) {
    int index = -1;
    pthread_mutex_lock(&maester->shoppingLists_mutex);
    
    for (int i = 0; i < maester->num_shopping_lists; i++) {
        if (strcmp(maester->received_lists[i].filename, filename) == 0) {
            index = i;
            break;
        }
    }

    if (index != -1) {
        free(maester->received_lists[index].filename);
        free(maester->received_lists[index].md5sum);

        for (int j = index; j < maester->num_shopping_lists - 1; j++) {
            maester->received_lists[j] = maester->received_lists[j + 1];
        }
        maester->num_shopping_lists--;

        if (maester->num_shopping_lists == 0) {
            free(maester->received_lists);
            maester->received_lists = NULL;
        } else {
            PendingList* temp = realloc(maester->received_lists, maester->num_shopping_lists * sizeof(PendingList));
            if (temp != NULL) {
                maester->received_lists = temp;
            }
        }
    }

    pthread_mutex_unlock(&maester->shoppingLists_mutex);
}

void markListProductsDone(Maester* maester, char* realm_name) {
    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);
    
    pthread_mutex_lock(&maester->pledge_mutex);
    for (int i = 0; i < maester->num_routes; i++) {
        if (strcmp(maester->routes[i].kingdom, upper_realm_name) == 0) {
            maester->routes[i].list_products_done = 1; 
            break;  
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    ffree(upper_realm_name);
}

int alreadyListedProducts(Maester* maester, char* realm_name) {
    char* upper_realm_name = malloc(strlen(realm_name) + 1);
    strcpy(upper_realm_name, realm_name);
    toUpper(upper_realm_name);
    
    int list_done = 0;
    pthread_mutex_lock(&maester->pledge_mutex);
    for (int i = 0; i < maester->num_routes; i++) {
        if (strcmp(maester->routes[i].kingdom, upper_realm_name) == 0) {
            list_done = maester->routes[i].list_products_done;
            break;
        }
    }
    pthread_mutex_unlock(&maester->pledge_mutex);
    ffree(upper_realm_name);

    return list_done; 
}
















