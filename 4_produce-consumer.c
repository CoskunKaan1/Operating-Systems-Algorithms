
#include <stdio.h>       // printf(), perror()
#include <stdlib.h>      // Genel yardımcı fonksiyonlar
#include <pthread.h>     // Thread ve Mutex fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları
#include <unistd.h>      // usleep()
#include <errno.h>       // EINTR hata kodu

/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Bu program Producer-Consumer (Üretici-Tüketici)
problemini simüle etmektedir.

Programda toplam 8 thread oluşturulmaktadır.
Bunların 4 tanesi Producer (Üretici),
4 tanesi ise Consumer (Tüketici) görevindedir.

Producer thread'ler yeni ürünler oluşturur
ve ortak bir Buffer içerisine yerleştirir.

Consumer thread'ler ise Buffer içerisindeki
ürünleri alarak tüketir.

Buffer kapasitesi 10 olarak belirlenmiştir.
Bu nedenle aynı anda en fazla 10 ürün
Buffer içerisinde saklanabilir.

Programda iki Semaphore kullanılır:

1. semEmpty:
   Buffer içerisindeki boş alanları takip eder.
   Başlangıç değeri 10'dur.

2. semFull:
   Buffer içerisindeki dolu alanları takip eder.
   Başlangıç değeri 0'dır.

Producer, ürün eklemeden önce semEmpty ile
boş alan bulunmasını bekler.

Consumer, ürün almadan önce semFull ile
tüketilecek ürün bulunmasını bekler.

Ayrıca Buffer'a erişim sırasında Mutex
kullanılmaktadır.

Mutex, birden fazla thread'in aynı anda
Buffer ve count değişkenini değiştirmesini
engelleyerek Race Condition problemini önler.

Her Producer 5 ürün oluşturur.
Her Consumer 5 ürün tüketir.

Toplam 20 ürün üretilir ve 20 ürün tüketilir.

Bu örnekte ürünler Buffer'ın sonuna eklenir
ve sonundan alınır. Yani LIFO mantığı kullanılır.

Programın amacı, Mutex ve Semaphore yapılarını
birlikte kullanarak thread'ler arasında güvenli
veri paylaşımı sağlamaktır.

    *SLAYT 4*

=========================================================
*/

// Toplam thread sayısı
#define THREAD_NUMS 8

// Buffer'ın maksimum kapasitesi
#define BUFFER_SIZE 10

// Her Producer'ın üreteceği ürün sayısı
#define ITEMS_PER_PRODUCER 5

// Ortak Buffer
int buffer[BUFFER_SIZE];

// Buffer'daki mevcut ürün sayısı
int count = 0;

// Buffer'a erişimi koruyan Mutex
pthread_mutex_t bufferMutex;

// Dolu ve boş alanları takip eden Semaphore'lar
// semEmpty, üreticiye boş yer olup olmadığını bildirir. semFull ise tüketiciye alınabilecek ürün bulunup bulunmadığını bildirir.
sem_t semFull;
sem_t semEmpty;

// Semaphore beklemesini, sinyal kesintilerine
// karşı güvenli şekilde gerçekleştiren fonksiyon
void waitSemaphore(sem_t* sem)
{
    while (sem_wait(sem) == -1)
    {
        if (errno != EINTR)
        {
            perror("sem_wait failed");
            exit(EXIT_FAILURE);
        }
    }
}

// PRODUCER (ÜRETİCİ) FONKSİYONU
void* producer(void* args)
{
    // Thread'in kendisine ait numarasını al.
    int id = *(int*)args;

    // Her Producer 5 ürün üretir.
    for (int i = 0; i < ITEMS_PER_PRODUCER; i++)
    {
        // Her üreticiye ait farklı ürün değerleri
        int x = id * 100 + i + 1;

        // Buffer'da boş alan olmasını bekle.
        // Boş alan yoksa Producer burada bekler.
        waitSemaphore(&semEmpty);

        // Ortak Buffer'a güvenli erişim için
        // Mutex kilidini al.
        pthread_mutex_lock(&bufferMutex);

        // Üretilen ürünü Buffer'a ekle.
        buffer[count] = x;

        // Buffer'daki ürün sayısını artır.
        count++;

        // Üretim işlemini ekrana yazdır.
        printf("Producer %d produced: %d | Buffer count: %d\n",
               id, x, count);

        // Kritik bölgeden çık ve kilidi bırak.
        pthread_mutex_unlock(&bufferMutex);

        // Yeni bir dolu alan bulunduğunu bildir.
        sem_post(&semFull);

        // Üretim işlemleri arasında kısa bekleme
        usleep(100000);
    }

    return NULL;
}

// CONSUMER (TÜKETİCİ) FONKSİYONU
void* consumer(void* args)
{
    // Thread'in kendisine ait numarasını al.
    int id = *(int*)args;

    // Her Consumer 5 ürün tüketir.
    for (int i = 0; i < ITEMS_PER_PRODUCER; i++)
    {
        // Buffer'da ürün bulunmasını bekle.
        // Buffer boşsa Consumer burada bekler.
        waitSemaphore(&semFull);

        // Ortak Buffer'a erişim için Mutex al.
        pthread_mutex_lock(&bufferMutex);

        // Buffer'ın sonundaki ürünü al.
        int y = buffer[count - 1];

        // Buffer'daki ürün sayısını azalt.
        count--;

        // Tüketilen ürünü ekrana yazdır.
        printf("Consumer %d consumed: %d | Buffer count: %d\n",
               id, y, count);

        // Kritik bölgeden çık ve Mutex'i bırak.
        pthread_mutex_unlock(&bufferMutex);

        // Buffer'da yeni bir boş alan oluştuğunu bildir.
        sem_post(&semEmpty);

        // Tüketim işlemleri arasında kısa bekleme
        usleep(150000);
    }

    return NULL;
}

int main()
{
    // 8 thread'in tanımlayıcılarını saklayan dizi
    pthread_t th[THREAD_NUMS];

    // Her thread'e verilecek numaralar
    int ids[THREAD_NUMS];

    // Mutex'i başlat.
    if (pthread_mutex_init(&bufferMutex, NULL) != 0)
    {
        fprintf(stderr, "Mutex initialization failed\n");
        return 1;
    }

    // Buffer başlangıçta tamamen boş.
    // Bu nedenle 10 boş alan bulunur.
    if (sem_init(&semEmpty, 0, BUFFER_SIZE) != 0)
    {
        perror("semEmpty initialization failed");
        pthread_mutex_destroy(&bufferMutex);
        return 1;
    }

    // Başlangıçta Buffer'da hiç ürün yok.
    // Dolu alan sayısı 0'dır.
    if (sem_init(&semFull, 0, 0) != 0)
    {
        perror("semFull initialization failed");
        sem_destroy(&semEmpty);
        pthread_mutex_destroy(&bufferMutex);
        return 1;
    }

    // 8 thread oluşturulur.
    for (int i = 0; i < THREAD_NUMS; i++)
    {
        // Her thread'e ayrı kimlik atanır.
        ids[i] = i / 2;

        // Çift indeksli thread'ler Producer olur.
        if (i % 2 == 0)
        {
            pthread_create(&th[i], NULL,
                           producer, &ids[i]);
        }
        else
        {
            // Tek indeksli thread'ler Consumer olur.
            pthread_create(&th[i], NULL,
                           consumer, &ids[i]);
        }
    }

    // Bütün thread'lerin tamamlanmasını bekle.
    for (int i = 0; i < THREAD_NUMS; i++)
    {
        pthread_join(th[i], NULL);
    }

    // Mutex ve Semaphore kaynaklarını temizle.
    pthread_mutex_destroy(&bufferMutex);
    sem_destroy(&semEmpty);
    sem_destroy(&semFull);

    // Sonuçları ekrana yazdır.
    printf("\nAll production and consumption completed.\n");
    printf("Final buffer count: %d\n", count);

    return 0;
}
