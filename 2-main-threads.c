
#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <unistd.h>     // sleep(), getpid()
#include <pthread.h>    // Thread fonksiyonları

// Global değişken tanımlanır.
// Aynı process içindeki thread'ler bu değişkeni paylaşır.
int x = 2;

// Birinci thread'in çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Ortak global değişkenin değerini 1 artır.
    x++;

    // Birinci thread bu işlemi yaptığı için ikinci thread de x değerini 3 olarak okuyacaktır.

    // Thread 2 saniye bekler.
    sleep(2);

    // Güncel x değerini ekrana yazdır.
    printf("Thread 1 - Value of x: %d\n", x);

    // Thread'in ait olduğu process'in PID değerini göster.
    printf("Process ID: %d\n", getpid());

    return NULL;
}

// İkinci thread'in çalıştıracağı fonksiyon
void* routine2(void* arg)
{
    // Thread 2 saniye bekler.
    sleep(2);

    // Birinci thread'in değiştirdiği x değerini okur.
    printf("Thread 2 - Value of x: %d\n", x);

    // Her iki thread de aynı process'e ait olduğu için PID aynı olacaktır.
    printf("Process ID: %d\n", getpid());

    return NULL;
}

int main()
{

    // Birinci thread tahtadaki sayıyı değiştirirse ikinci thread de aynı tahtaya baktığında güncellenmiş sayıyı görür.


    // İki thread tanımlanır.
    pthread_t t1, t2;

    // Birinci thread oluşturulur.
    pthread_create(&t1, NULL, routine, NULL);

    // Birinci thread'in bitmesi beklenir.
    pthread_join(t1, NULL);

    // Birinci thread tamamlandıktan sonra ikinci oluşturulur.
    pthread_create(&t2, NULL, routine2, NULL);

    // İkinci thread'in tamamlanması beklenir.
    pthread_join(t2, NULL);

    
    // Birinci thread oluşturulduğunda routine() fonksiyonunu çalıştırıyor ve x değişkenini bir artırıyor. Böylece başlangıçta 2 olan değer 3'e yükseliyor.
    // Birinci thread'in bitmesini bekledikten sonra ikinci thread'i oluşturuyoruz.
    // Böylece ikinci thread'in her zaman birinci thread tarafından güncellenmiş x değerini okumasını sağlıyoruz.


    return 0;
}
