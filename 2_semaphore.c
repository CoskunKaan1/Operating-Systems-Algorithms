
#include <stdio.h>       // printf(), fprintf()
#include <stdlib.h>      // malloc(), free()
#include <unistd.h>      // sleep()
#include <pthread.h>     // Thread fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları

// Oluşturulacak toplam thread sayısı
#define THREAD_NUM 4


/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Bu programda toplam 4 thread oluşturulmaktadır.

Thread'lerin hepsi aynı routine() fonksiyonunu
çalıştırmaktadır.

Ancak bu thread'lerin hepsi aynı anda işlem
yapamamaktadır. Çünkü Semaphore başlangıç
değeri 2 olarak belirlenmiştir.

Bu nedenle aynı anda en fazla 2 thread
Semaphore'dan izin alarak işlem yapabilir.

Bir thread sem_wait() fonksiyonunu çağırdığında
Semaphore'dan izin almaya çalışır.

Eğer Semaphore'da kullanılabilir izin varsa,
thread işlemine devam eder.

Eğer Semaphore değeri 0 ise yeni gelen thread,
başka bir thread izin bırakana kadar bekler.

İzin alan thread 1 saniye boyunca işlem yapar.

İşlemi tamamladıktan sonra sem_post() fonksiyonu
ile Semaphore iznini geri bırakır.

Böylece bekleyen başka bir thread işlem yapma
hakkı kazanabilir.

Main Thread ise pthread_join() kullanarak
oluşturulan bütün thread'lerin bitmesini bekler.

Son olarak sem_destroy() fonksiyonuyla
Semaphore temizlenir.

Bu uygulamanın amacı, Semaphore kullanarak
ortak bir kaynağa aynı anda erişebilecek thread
sayısını sınırlandırmaktır.

Mutex genellikle aynı anda tek bir thread'in
kritik bölgeye girmesini sağlarken, başlangıç
değeri 2 olan bu Semaphore aynı anda en fazla
2 thread'in ilerlemesine izin verir.

    *SLAYT 2*

    Mutex-Semafor Arası Fark: *SLAYT 3*

=========================================================
*/



// Thread'lerin ortak kullanacağı Semaphore
sem_t semaphore;

// Thread'lerin çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Main Thread'den gönderilen thread numarasını al.
    int id = *(int*)arg;

    // Dinamik olarak ayrılan belleği serbest bırak.
    free(arg);

    // Thread Semaphore'a erişmek istiyor.
    printf("Thread %d is waiting...\n", id);

    // Semaphore'dan izin al.
    // Değer 0 ise thread burada bekler.
    // İzin alındığında Semaphore değeri 1 azalır.
    sem_wait(&semaphore);

    // Semaphore'dan izin alan thread bu bölüme girer.
    printf("Thread %d entered\n", id);

    // Thread 1 saniye boyunca işlem yapar.
    sleep(1);

    // Thread işlemini tamamladı.
    printf("Thread %d finished\n", id);

    // Semaphore iznini geri bırak.
    // Semaphore değeri 1 artar.
    sem_post(&semaphore);

    return NULL;
}

int main()
{
    // Dört thread'in tanımlayıcılarını saklar.
    pthread_t th[THREAD_NUM];

    // Semaphore başlangıç değeri 2 olarak belirlenir.
    // 0 -> Aynı process içerisindeki thread'ler paylaşır.
    // 2 -> Aynı anda en fazla 2 thread izin alabilir.
    if (sem_init(&semaphore, 0, 2) != 0)
    {
        perror("Semaphore initialization failed");
        return 1;
    }

    // Başarıyla oluşturulan thread sayısını tutar.
    int created = 0;

    // Dört thread oluşturulur.
    for (int i = 0; i < THREAD_NUM; i++)
    {
        // Her thread için ayrı bir numara oluştur.
        int* id = malloc(sizeof(int));

        if (id == NULL)
        {
            perror("Memory allocation failed");
            break;
        }

        // Thread numarasını belleğe yaz.
        *id = i;

        // Yeni thread oluştur.
        if (pthread_create(&th[i], NULL, routine, id) != 0)
        {
            fprintf(stderr, "Thread creation failed\n");
            free(id);
            break;
        }

        created++;
    }

    // Oluşturulan bütün thread'lerin bitmesini bekle.
    for (int i = 0; i < created; i++)
    {
        pthread_join(th[i], NULL);
    }

    // Artık Semaphore kullanılmayacağı için temizle.
    sem_destroy(&semaphore);

    return 0;
}

