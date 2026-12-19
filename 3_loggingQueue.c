
#include <stdio.h>       // printf(), perror()
#include <stdlib.h>      // malloc(), free()
#include <unistd.h>      // sleep()
#include <pthread.h>     // Thread fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları
#include <errno.h>       // EINTR hata kodu


/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Bu programda toplam 32 thread oluşturulmaktadır.

Her thread, sisteme giriş yapmak isteyen bir
kullanıcıyı temsil etmektedir.

Ancak sistemin aynı anda yalnızca 3 kullanıcıya
hizmet verebildiği varsayılmaktadır.

Bu nedenle Semaphore başlangıç değeri 3 olarak
belirlenmiştir.

Her thread çalışmaya başladığında önce giriş
kuyruğunda beklediğini ekrana yazdırır.

Ardından sem_wait() fonksiyonunu kullanarak
Semaphore'dan giriş izni almaya çalışır.

Eğer kullanılabilir izin varsa thread sisteme
giriş yapar ve işlemine devam eder.

Eğer üç izin de kullanımdaysa yeni gelen thread,
başka bir thread çıkış yapana kadar bekler.

Sisteme giriş yapan thread 1 saniye boyunca
işlem gerçekleştirir.

İşlemini tamamlayan thread çıkış yapar ve
sem_post() fonksiyonunu çağırarak kullandığı
Semaphore iznini geri bırakır.

Böylece bekleyen başka bir thread sisteme
giriş yapabilir.

Bu işlem 32 thread'in tamamı çalışmasını
bitirene kadar devam eder.

Main Thread, pthread_join() fonksiyonlarıyla
bütün thread'lerin tamamlanmasını bekler.

Son olarak Semaphore temizlenir ve program
sonlandırılır.

Bu uygulamanın amacı, Semaphore kullanarak
çok sayıda thread'in sınırlı kapasitedeki
bir kaynağa erişimini kontrol etmektir.

ÖNEMLİ SONUÇ:

32 thread bulunmasına rağmen aynı anda
en fazla 3 thread sistemin giriş iznini
kullanabilir.

Semaphore sayesinde sistem kapasitesi aşılmaz
ve kaynaklara erişim kontrollü biçimde
gerçekleştirilir.
=========================================================
*/


// Sisteme giriş yapmaya çalışacak toplam thread sayısı
#define THREAD_NUM 32

// Aynı anda giriş yapabilecek maksimum thread sayısı
#define MAX_USERS 3

// Thread'lerin ortak kullanacağı Semaphore
sem_t semaphore;

// Her thread'in çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Thread'e gönderilen numarayı al.
    int id = *(int*)arg;

    // Dinamik ayrılan belleği serbest bırak.
    free(arg);

    // Thread sisteme giriş yapmak istiyor.
    printf("Thread %d is waiting in login queue...\n", id);

    // Semaphore'dan giriş izni almaya çalış.
    // Üç izin de kullanımdaysa burada bekler.
    // Sinyal nedeniyle kesilirse yeniden dener.
    while (sem_wait(&semaphore) == -1)
    {
        if (errno != EINTR)
        {
            perror("sem_wait failed");
            return NULL;
        }
    }

    // Semaphore izni başarıyla alındı.
    printf("Thread %d logged in.\n", id);

    // Thread 1 saniye boyunca sistemi kullanır.
    // Bu süre boyunca Semaphore iznini tutar.
    sleep(1);

    // Thread işlemini tamamladı.
    printf("Thread %d logged out.\n", id);

    // Kullanılan izni Semaphore'a geri bırak.
    sem_post(&semaphore);

    // Thread çalışmasını sonlandır.
    return NULL;
}

int main()
{
    // 32 thread'in tanımlayıcılarını tutacak dizi
    pthread_t th[THREAD_NUM];

    // Semaphore başlangıç değeri 3 olarak belirlenir.
    // 0 -> Aynı process içindeki thread'ler paylaşır.
    // 3 -> Aynı anda en fazla 3 thread giriş yapabilir.
    if (sem_init(&semaphore, 0, MAX_USERS) != 0)
    {
        perror("Semaphore initialization failed");
        return 1;
    }

    // Başarıyla oluşturulan thread sayısı
    int created = 0;

    // 32 thread oluşturulur.
    for (int i = 0; i < THREAD_NUM; i++)
    {
        // Her thread için ayrı bir numara saklanır.
        int* id = malloc(sizeof(int));

        // Bellek ayırma işlemi kontrol edilir.
        if (id == NULL)
        {
            perror("Memory allocation failed");
            break;
        }

        // Thread numarası atanır.
        *id = i;

        // Thread oluşturulur.
        if (pthread_create(&th[i], NULL, routine, id) != 0)
        {
            fprintf(stderr, "Thread creation failed\n");
            free(id);
            break;
        }

        created++;
    }

    // Oluşturulan bütün thread'lerin tamamlanması beklenir.
    for (int i = 0; i < created; i++)
    {
        pthread_join(th[i], NULL);
    }

    // Artık Semaphore kullanılmadığından temizlenir.
    sem_destroy(&semaphore);

    printf("\nAll threads have completed.\n");

    return 0;

    // Bir bilgisayar laboratuvarında üç boş bilgisayar olduğunu düşünelim. Ancak laboratuvara girmek isteyen 32 öğrenci var.
    // Aynı anda yalnızca üç öğrenci bilgisayar kullanabilir.
    // Bilgisayarlardan biri boşaldığında bekleyen başka bir öğrenci kullanmaya başlayabilir.

}
