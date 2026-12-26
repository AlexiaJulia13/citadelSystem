#ifndef _PRODUCTS_MANAGER_H_
#define _PRODUCTS_MANAGER_H_

#include "../utils/utilities.h"


int addStockListInfo(Maester* maester, int envoy_id, char* filename, char* md5sum, char* fileSize);
int addShoppingListInfo(Maester* maester, char* filename, char* md5sum, long fileSize);
PendingList* findShoppingListInfo(Maester* maester, char* filename);
void removeShoppingListInfo(Maester* maester, char* filename);
int getShoppingListInfo(Maester* maester, char* filename, PendingList* snap);
void updateShoppingListSize(Maester* maester, char* filename, long current_fileSize);

void printListProducts(char* stock_filepath, char* realm_name);

void markListProductsDone(Maester* maester, char* realm_name);
int alreadyListedProducts(Maester* maester, char* realm_name);

#endif