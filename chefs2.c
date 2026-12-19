#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
// 10 adet chef bir fırını kullanarak yemek yapacaktır. Fırın gaz ile çalışmaktadır.
// Her bir yemek toplam gaz miktarından harcamaktadır. Ustalar ortak fırını kullanarak çalışmalıdır.
// Aynı anda yalnızca bir yemek yapılmalıdır. Toplam 100 birim gaz olan fırını 10 usta kullansın.
// Yemek yapmak için yeterli gaz yoksa usta eve gitsin.
// chef = threads
// stove = shared data ( mutex)

pthread_mutex_t stoveMutex[4];
int stoveFuel[4] = {50, 50, 50, 50};

void *routine(void *arg)
{
    for (int i = 0; i < 4; i++)
    {
        if (pthread_mutex_trylock(&stoveMutex[i]) == 0)
        {
            int fuelNeeded = (rand() % 30);
            if (stoveFuel[i] - fuelNeeded < 0)
            {
                printf("Fuel needed: %d, Fuel left : %d, Not enough fuel, going home...\n", fuelNeeded, stoveFuel[i]);
            }
            else
            {
                stoveFuel[i] -= fuelNeeded;
                usleep(500000);
                printf("Stove: %p, Fuel left: %d\n",&stoveFuel[i],stoveFuel[i]);
            }
            pthread_mutex_unlock(&stoveMutex[i]);
            break;
        }else{
            if(i==3){
                printf("There is no empty stove please wait\n");
                usleep(300000);
                i=0;
            }
        }
    }
}

int main(int argc, char const *argv[])
{
    srand(time(NULL));
    pthread_t th[10];
    for (int i = 0; i < 4; i++)
    {
        pthread_mutex_init(&stoveMutex[i], NULL);
    }
    for (int i = 0; i < 10; i++)
    {
        if (pthread_create(&th[i], NULL, &routine, NULL) != 0)
        {
            perror("Failed to create thread\n");
        }
    }
    for (int i = 0; i < 10; i++)
    {
        if (pthread_join(th[i], NULL) != 0)
        {
            perror("Failed to create thread\n");
        }
    }
    for (int i = 0; i < 4; i++)
    {
        pthread_mutex_destroy(&stoveMutex[i]);
    }
    return 0;
}
