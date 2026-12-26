all: Maester

maester.o: maester.c ui/commands.h ui/userInterface.h utils/utilities.h config/configRealm.h network/network.h network/envoy.h
	gcc -Wall -Wextra -c maester.c

commands.o: ui/commands.c utils/utilities.h ui/userInterface.h network/network.h management/pledgeManager.h management/productsManager.h
	gcc -Wall -Wextra -c ui/commands.c

envoy.o: network/envoy.c utils/utilities.h globals.h ui/commands.h
	gcc -Wall -Wextra -c network/envoy.c

configRealm.o: config/configRealm.c utils/utilities.h management/inventory.h
	gcc -Wall -Wextra -c config/configRealm.c

inventory.o: management/inventory.c utils/utilities.h
	gcc -Wall -Wextra -c management/inventory.c

userInterface.o: ui/userInterface.c utils/utilities.h
	gcc -Wall -Wextra -c ui/userInterface.c

utilities.o: utils/utilities.c globals.h utils/semaphore.h
	gcc -Wall -Wextra -c utils/utilities.c

trama.o: network/trama.c network/trama.h utils/utilities.h management/inventory.h
	gcc -Wall -Wextra -c network/trama.c

network.o: network/network.c network/network.h network/trama.h management/inventory.h management/pledgeManager.h management/productsManager.h
	gcc -Wall -Wextra -c network/network.c

semaphore.o: utils/semaphore.c utils/semaphore.h
	gcc -Wall -Wextra -c utils/semaphore.c

pledgeManager.o: management/pledgeManager.c utils/utilities.h
	gcc -Wall -Wextra -c management/pledgeManager.c

productsManager.o: management/productsManager.c management/productsManager.h utils/utilities.h
	gcc -Wall -Wextra -c management/productsManager.c

Maester: maester.o commands.o configRealm.o inventory.o userInterface.o utilities.o trama.o network.o pledgeManager.o productsManager.o semaphore.o envoy.o
	gcc maester.o commands.o configRealm.o inventory.o userInterface.o utilities.o trama.o network.o pledgeManager.o productsManager.o semaphore.o envoy.o -o Maester -lm -pthread

.PHONY: all clean
clean:
	rm -f *.o Maester