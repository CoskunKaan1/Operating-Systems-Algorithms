#include <stdio.h>       // printf(), fprintf(), perror()
#include <stdlib.h>      // malloc(), free(), rand_r(), exit()
#include <pthread.h>     // Thread ve Mutex fonksiyonlari
#include <semaphore.h>   // Semaphore fonksiyonlari
#include <unistd.h>      // usleep()
#include <time.h>        // time()
#include <errno.h>       // EINTR
#include <string.h>      // strerror()

/*
=========================================================
PROGRAMIN GENEL ACIKLAMASI
=========================================================

Bu program Readers-Writers (Okuyucular-Yazicilar)
probleminin okuyucu oncelikli cozumunu gosterir.

5 Reader (okuyucu) ve 2 Writer (yazici) thread vardir.
Her thread 8 kez islem yapar.

Reader'lar shared_data degiskenini okur.
Birden fazla Reader ayni anda okuma yapabilir.

Writer'lar shared_data degerini 1 artirir.
Bir Writer yazarken baska bir Reader veya Writer
ortak veriye erisemez.

read_count aktif okuyucu sayisidir.
readCountMutex, read_count degiskenini korur.
rw_mutex Semaphore'u ortak veriye erisimi duzenler.

Ilk Reader rw_mutex iznini alir; diger Reader'lar
okuma grubuna katilabilir. Son Reader ayrilirken
rw_mutex iznini birakir. Writer ise bu izni tek
basina almak zorundadir.

Bu cozumde okuyucularin onceligi vardir. Cok sayida
Reader surekli gelirse Writer uzun sure bekleyebilir
(writer starvation / yazici acligi).

2 Writer x 8 yazma = 16 artirma yapildigi icin
normal tamamlanmada shared_data degeri 16 olur.

=========================================================
*/

#define NUM_READERS 5   // Toplam okuyucu thread sayisi
#define NUM_WRITERS 2   // Toplam yazici thread sayisi
#define LOOPS 8         // Her thread'in islem sayisi

int shared_data = 0;   // Butun thread'lerin paylastigi veri
int read_count = 0;    // Aktif okuyucu sayisi

pthread_mutex_t readCountMutex; // read_count degiskenini korur
sem_t rw_mutex;                 // Okuyucular/yazicilar icin erisim izni

// sem_wait() bir sinyal ile kesilirse beklemeyi tekrar dene.
void waitSemaphore(sem_t *sem)
{
    while (sem_wait(sem) == -1)
    {
        if (errno != EINTR)
        {
            perror("sem_wait hatasi");
            exit(EXIT_FAILURE);
        }
    }
}

// READER (OKUYUCU) THREAD'I
void *reader(void *arg)
{
    // Thread'e ait kimligi al ve ayrilmis bellegi serbest birak.
    int id = *(int *)arg;
    free(arg);

    // Her thread icin bagimsiz rastgele sayi durumu kullan.
    unsigned int seed = (unsigned int)time(NULL) ^
                        (unsigned int)(id + 1) * 12345U;

    for (int i = 0; i < LOOPS; i++)
    {
        // Aktif okuyucu sayisini guvenli bicimde degistir.
        pthread_mutex_lock(&readCountMutex);
        read_count++;

        // Ilk okuyucu ortak veri icin erisim izni alir.
        // Writer yaziyorsa burada bekler.
        if (read_count == 1)
        {
            waitSemaphore(&rw_mutex);
        }

        // Diger okuyucular ayni gruba katilabilir.
        pthread_mutex_unlock(&readCountMutex);

        // OKUMA BOLGESI: Birden fazla Reader ayni anda okuyabilir.
        printf("[R%d] Okuyor: shared_data = %d\n", id, shared_data);
        usleep(100000 + (rand_r(&seed) % 200000));

        // Okuma bitince aktif okuyucu sayisini azalt.
        pthread_mutex_lock(&readCountMutex);
        read_count--;

        // Son okuyucu cikiyorsa Writer'lara erisim hakki dogar.
        if (read_count == 0)
        {
            sem_post(&rw_mutex);
        }

        pthread_mutex_unlock(&readCountMutex);

        // Bir sonraki okuma oncesi kisa bekleme.
        usleep(100000 + (rand_r(&seed) % 300000));
    }

    return NULL;
}

// WRITER (YAZICI) THREAD'I
void *writer(void *arg)
{
    int id = *(int *)arg;
    free(arg);

    // Okuyuculardan farkli bir rastgele sayi baslangici kullan.
    unsigned int seed = (unsigned int)time(NULL) ^
                        (unsigned int)(id + 101) * 54321U;

    for (int i = 0; i < LOOPS; i++)
    {
        // Yazmadan once ortak veri icin tek erisim iznini al.
        // Okuyucular veya diger Writer varsa bekle.
        waitSemaphore(&rw_mutex);

        // YAZMA BOLGESI: Burada yalnizca bir Writer bulunur.
        int new_value = shared_data + 1;
        shared_data = new_value;
        printf("    [W%d] Yazdi: shared_data = %d\n", id, shared_data);

        // Yazma islemini simule et. Bu sirada izin tutulur.
        usleep(150000 + (rand_r(&seed) % 250000));

        // Yazma tamamlandi; diger thread'lere izin ver.
        sem_post(&rw_mutex);

        // Bir sonraki yazma oncesinde bekle.
        usleep(200000 + (rand_r(&seed) % 400000));
    }

    return NULL;
}

int main(void)
{
    // Thread tanimlayicilari
    pthread_t rth[NUM_READERS];
    pthread_t wth[NUM_WRITERS];

    // Okuyucu sayisini koruyan Mutex'i baslat.
    int result = pthread_mutex_init(&readCountMutex, NULL);
    if (result != 0)
    {
        fprintf(stderr, "Mutex baslatma hatasi: %s\n", strerror(result));
        return 1;
    }

    // rw_mutex baslangicta 1 erisim iznine sahiptir.
    if (sem_init(&rw_mutex, 0, 1) != 0)
    {
        perror("Semaphore baslatma hatasi");
        pthread_mutex_destroy(&readCountMutex);
        return 1;
    }

    // Reader thread'lerini olustur.
    for (int i = 0; i < NUM_READERS; i++)
    {
        int *id = malloc(sizeof(int));
        if (id == NULL)
        {
            perror("Reader icin bellek ayrilamadi");
            exit(EXIT_FAILURE);
        }
        *id = i;

        result = pthread_create(&rth[i], NULL, reader, id);
        if (result != 0)
        {
            fprintf(stderr, "Reader olusturma hatasi: %s\n", strerror(result));
            free(id);
            // Calisan thread'ler varken Mutex/Semaphore yok edilmez.
            exit(EXIT_FAILURE);
        }
    }

    // Writer thread'lerini olustur.
    for (int i = 0; i < NUM_WRITERS; i++)
    {
        int *id = malloc(sizeof(int));
        if (id == NULL)
        {
            perror("Writer icin bellek ayrilamadi");
            exit(EXIT_FAILURE);
        }
        *id = i;

        result = pthread_create(&wth[i], NULL, writer, id);
        if (result != 0)
        {
            fprintf(stderr, "Writer olusturma hatasi: %s\n", strerror(result));
            free(id);
            exit(EXIT_FAILURE);
        }
    }

    // Butun Reader thread'lerinin bitmesini bekle.
    for (int i = 0; i < NUM_READERS; i++)
    {
        result = pthread_join(rth[i], NULL);
        if (result != 0)
        {
            fprintf(stderr, "Reader join hatasi: %s\n", strerror(result));
            exit(EXIT_FAILURE);
        }
    }

    // Butun Writer thread'lerinin bitmesini bekle.
    for (int i = 0; i < NUM_WRITERS; i++)
    {
        result = pthread_join(wth[i], NULL);
        if (result != 0)
        {
            fprintf(stderr, "Writer join hatasi: %s\n", strerror(result));
            exit(EXIT_FAILURE);
        }
    }

    // Tum thread'ler tamamlandiktan sonra kaynaklari temizle.
    sem_destroy(&rw_mutex);
    pthread_mutex_destroy(&readCountMutex);

    printf("\nBitti. Final shared_data = %d\n", shared_data);
    return 0;
}

//Bu programda beş Reader ve iki Writer thread bulunuyor. Reader'lar ortak veriyi okumak, Writer'lar ise bu veriyi değiştirmek istiyor.
//Birden fazla Reader aynı anda okuma yapabiliyor.
//Ancak bir Writer veri yazarken başka hiçbir thread'in ortak veriye erişmesine izin verilmiyor.
//Aktif Reader sayısını Mutex ile koruyoruz.
//İlk Reader ortak veriye erişim iznini alıyor, son Reader bu izni serbest bırakıyor.
//Writer ise veriyi güncellemek için Semaphore iznini tek başına alıyor.
//Böylece okuma ve yazma işlemleri birbirleriyle çakışmadan gerçekleştiriliyor.
//Bu örnek okuyucu öncelikli bir çözüm kullanıyor.
//Ancak sürekli yeni okuyucular gelirse yazıcıların uzun süre bekleyebilmesi gibi bir dezavantajı bulunuyor.