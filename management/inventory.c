#include "inventory.h"

//Lee un producto (binario) de un file descriptor
int readStockBinary(int fd_file, Product* product){
    int n;
    n = read(fd_file, product, sizeof(Product));
    return n;
}

//Lee todos los productos de un archivo y los guarda en un array dinamico
void readDataStock(char* file, Product** products, int* nProducts){
    Product productAux;
    int fd_fileStock = open(file, O_RDONLY);
    if (fd_fileStock < 0) {
        print("Error opening the stock file.\n");
    }
    else{
        while(1){    
            if(!readStockBinary(fd_fileStock, &productAux)){
                break;
            }else{
                srealloc((void**) *(&products), ((*nProducts) + 1) * sizeof(Product));
                if (products == NULL) {
                    close(fd_fileStock);
                }

                (*products)[*nProducts] = productAux;
                (*nProducts)++;
            }
        }
        close(fd_fileStock);
    }
}

//Carga el inventario inicial desde el .db y devuelve la estructura Inventory montada lista para usar.
Inventory readInventory(char* file){
    Product* products = NULL;
    int nProducts = 0;
    Inventory inventory;

    readDataStock(file, &products, &nProducts);
    inventory.num_products = nProducts;
    inventory.products = products;

    return inventory;
}

//Libera la memoria del array de productos cuando ya no se usa
void freeInventory(Inventory* inventory){
    inventory->num_products = 0;
    ffree(inventory->products);
}

//Añade un producto a la lista dinamica
void addSingleProductToInventory(Realm* realm, char* product_name, int quantity, float weight) {
    for (int i = 0; i < realm->inventory.num_products; i++) {
        Product* product = &realm->inventory.products[i];
        if (strcmp(product->name, product_name) == 0) {
            product->amount += quantity;
            return;
        }
    }

    Product* tmp = realloc(realm->inventory.products, sizeof(Product) * (realm->inventory.num_products + 1));
    if (tmp == NULL) {
        print("realloc error");
        return;
    }
    realm->inventory.products = tmp;

    Product* new_product = &realm->inventory.products[realm->inventory.num_products];
    memset(new_product, 0, sizeof(Product)); 
    strcpy(new_product->name, product_name);

    new_product->amount = quantity;
    new_product->weight = weight; 
    realm->inventory.num_products++;
}

//Actualiza totalmente la lista dinamica con todos los objetos de la lista de la compra
void addAllProductsToInventory(char* shopping_list_txt, Realm* realm, Inventory inv_other_realm) { 
    int fd = open(shopping_list_txt, O_RDONLY);
    if (fd < 0) {
        print("Error opening shopping list file\n");
        return;
    }

    char* object = NULL;
    char* quantity_str = NULL;
    while (parseFile(fd, &object, '\n') >= 0) {
        if (object == NULL) break;
        if (parseFile(fd, &quantity_str, '\n') < 0 || quantity_str == NULL) {
            ffree(object);
            break;
        }
        int quantity = atoi(quantity_str);
        
        float weight = 0.0f;
        for (int i = 0; i < inv_other_realm.num_products; i++) {
            if (strcmp(inv_other_realm.products[i].name, object) == 0) {
                weight = inv_other_realm.products[i].weight;
                break;
            }
        }
        
        addSingleProductToInventory(realm, object, quantity, weight);
        ffree(object);
        ffree(quantity_str);
    }
    close(fd);
}

//Elimina un producto a la lista dinamica
void eliminateProductFromInventory(Realm* realm, char* product_name, int quantity) {
    for (int i = 0; i < realm->inventory.num_products; i++) {
        Product* product = &realm->inventory.products[i];
        if (strcmp(product->name, product_name) == 0 && product->amount >= quantity) {
            product->amount -= quantity;  
            return;
        }
    }
}

//Actualiza totalmente la lista dinamica eliminando los productos de la lista de la compra
void eliminateAllProductsFromInventory(char* shopping_list_txt, Realm* realm) {
    int fd = open(shopping_list_txt, O_RDONLY);
    if (fd < 0) {
        print("Error opening shopping list file\n");
        return;
    }
    char* object = NULL;
    char* quantity_str = NULL;
    while (parseFile(fd, &object, '\n') >= 0) {
        if (object == NULL) break;
        if (parseFile(fd, &quantity_str, '\n') < 0 || quantity_str == NULL) {
            ffree(object);
            break;
        }
        int quantity = atoi(quantity_str);
        eliminateProductFromInventory(realm, object, quantity);
        ffree(object);
        ffree(quantity_str);
    }
    close(fd);
}

//Update el file de .db con la info que esta lista dinamica.
void saveInventoryChangesInFile(Realm* realm) {
    char* filename_stock = NULL;
    asprintf(&filename_stock, "%s_stock.db", realm->maester.user_dir);
    
    int fd = open(filename_stock, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        print("Error opening inventory file for writing\n");
        ffree(filename_stock);
        return;
    }

    for (int i = 0; i < realm->inventory.num_products; i++) {
        Product* product = &realm->inventory.products[i];
        write(fd, product, sizeof(Product));
    }
    
    close(fd);
    ffree(filename_stock);
}


//START: VALIDEZ DE LA SHOPPING LIST!

//Mira por un objeto su estado dentro de la lista dinamica del inventario.
//1 si esta b
//0 si falta unidades del objeto
//-1 si no existe el producto
int validProductInInventory(Realm* realm, char* product_name, int min_quantity) {
    for (int i = 0; i < realm->inventory.num_products; i++) {
        Product* product = &realm->inventory.products[i];
        if (strcmp(product->name, product_name) == 0) {
            if (product->amount >= min_quantity) {
                return PRODUCT_OK;
            } else {
                return PRODUCT_NOT_ENOUGH;
            }
        }
    }
    return PRODUCT_NOT_FOUND;
}

//Entra en la lista de la compra y mira si es valida.
//1 todo correcto
//0 si faltan unidades del agun objeto
//-1 si no existe algun objeto
int validShoppingList(char* shopping_list_txt, Realm* realm) {
    int fd = open(shopping_list_txt, O_RDONLY);
    if (fd < 0) {
        print("Error opening shopping list file\n");
        return PRODUCT_NOT_FOUND;
    }

    char* object = NULL;
    char* quantity_str = NULL;
    int outcome = PRODUCT_OK;

    while (parseFile(fd, &object, '\n') >= 0) {
        if (object == NULL) break;

        if (parseFile(fd, &quantity_str, '\n') < 0 || quantity_str == NULL) {
            ffree(object);
            outcome = PRODUCT_NOT_FOUND;
            break;
        }

        int quantity = atoi(quantity_str);
        outcome = validProductInInventory(realm, object, quantity);
        
        
        ffree(object);
        ffree(quantity_str);
        
        if (outcome != PRODUCT_OK) {
            break;
        }
    }
    close(fd);
    return outcome;
}
//FIN: VALIDEZ DE LA SHOPPING LIST!


//devuelve el resultado de validar la lista de la compra y
// si es correcta actualiza el inventario eliminando los productos de la lista de la compra
int processShoppingList_REMOVE(Realm* realm, char* shopping_list_txt) {
    pthread_mutex_lock(&realm->maester.inventory_mutex); 

    //actualizar inventario a version mas reciente
    char* filename_stock = NULL;
    asprintf(&filename_stock, "%s_stock.db", realm->maester.user_dir);
    freeInventory(&realm->inventory);
    realm->inventory = readInventory(filename_stock);
    ffree(filename_stock);

    int validation_result = validShoppingList(shopping_list_txt, realm);
    if (validation_result == PRODUCT_OK) {
        eliminateAllProductsFromInventory(shopping_list_txt, realm);  
        saveInventoryChangesInFile(realm);   
    }
    pthread_mutex_unlock(&realm->maester.inventory_mutex); 
    return validation_result; 
}

//actualiza el inventario añadiendo los productos de la lista de la compra
void processShoppingList_ADD(Realm* realm, char* shopping_list_txt, char* shopped_realm) {

    char* products_other_realm = NULL; 
    char* lower_version = malloc(strlen(shopped_realm)+1); 
    strcpy(lower_version, shopped_realm); 
    toLowerCase(lower_version);
    asprintf(&products_other_realm, "%s/%s_stock.db", realm->maester.user_dir, lower_version);


    Inventory inv_other_realm = readInventory(products_other_realm);
    ffree(products_other_realm);
    ffree(lower_version);

    pthread_mutex_lock(&realm->maester.inventory_mutex); 
    //actualizar inventario version mas reciente
    char* filename_stock = NULL;
    asprintf(&filename_stock, "%s_stock.db", realm->maester.user_dir);
    freeInventory(&realm->inventory);
    realm->inventory = readInventory(filename_stock);
    ffree(filename_stock);

    addAllProductsToInventory(shopping_list_txt, realm, inv_other_realm);  
    saveInventoryChangesInFile(realm);   

    pthread_mutex_unlock(&realm->maester.inventory_mutex);

    freeInventory(&inv_other_realm);
}

void printListProducts(char* stock_filepath, char* realm_name) {
    char* buffer = NULL;
    char* display_name = NULL; 

    setDefaultKingdomName(realm_name, &display_name);
    asprintf(&buffer, "Listing products from %s:\n", display_name);
    printFile(1, buffer);
    ffree(buffer);
    ffree(display_name);

    Inventory inventory = readInventory(stock_filepath);

    for (int i = 0; i < inventory.num_products; i++) {
        asprintf(&buffer, "%d. %s (%d units)\n", i+1, inventory.products[i].name, inventory.products[i].amount);
        printFile(1, buffer);
        ffree(buffer);
    }
    freeInventory(&inventory);
    print("\n$ ");
}