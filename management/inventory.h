#ifndef _INVENTORY_H_
#define _INVENTORY_H_

#include "../utils/utilities.h"

#define PRODUCT_OK 1
#define PRODUCT_NOT_ENOUGH 0
#define PRODUCT_NOT_FOUND -1

Inventory readInventory(char* file);

void freeInventory(Inventory* inventory);

//devuelve el resultado de validar la lista de la compra y
// si es correcta actualiza el inventario eliminando los productos de la lista de la compra
int processShoppingList_REMOVE(Realm* realm, char* shopping_list_txt);

//actualiza el inventario añadiendo los productos de la lista de la compra
void processShoppingList_ADD(Realm* realm, char* shopping_list_txt, char* shopped_realm);
void printListProducts(char* stock_filepath, char* realm_name);

#endif

