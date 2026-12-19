#include <stdio.h>       // printf(), fprintf(), perror()
#include <stdlib.h>      // exit(), EXIT_FAILURE
#include <pthread.h>     // Thread oluşturma ve bekleme fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları
#include <unistd.h>      // sleep()
#include <errno.h>       // EINTR hata kodu
#include <string.h>      // strerror()

/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Bu program Dining Philosophers (Yemek Yiyen
Filozoflar) problemini simüle etmektedir.

Yuvarlak bir masa etrafında 5 filozof bulunur.
Masada toplam 5 yemek çubuğu vardır.

Her filozof ayrı bir thread ile temsil edilir.
Bir filozofun yemek yiyebilmesi için önce sol,
sonra sağ yemek çubuğunu alması gerekir.

Her çubuğu semafor ile koruyoruz. Her çubuğun
başlangıç değeri 1'dir; aynı anda yalnızca
bir filozof o çubuğu kullanabilir.

Bütün filozoflar aynı anda sol çubuklarını
alıp sağ çubukları beklerse deadlock oluşabilir.

Bu durumu önlemek için room adlı ek bir
Semaphore kullanıyoruz. room başlangıç değeri
4'tür. Aynı anda en fazla 4 filozof çubuk
almaya çalışabilir.

İki çubuğu alan filozof 2 saniye yemek yer.
Ardından çubukları ve room iznini bırakır.

Her filozof bir kez yemek yer. Bütün filozoflar
işini bitirdiğinde program sona erer.
=========================================================
*/

#define PHILOSOPHER_COUNT 5

// Her yemek çubuğu için ayrı Semaphore
sem_t chopstick[PHILOSOPHER_COUNT];

// Deadlock'u önlemek için giriş izni Semaphore'u
sem_t room;

// Semaphore izni alma işlemini güvenli biçimde uygular.
void waitSemaphore(sem_t *sem)
{
    // sem_wait() sinyal nedeniyle kesilirse yeniden dene.
    while (sem_wait(sem) == -1)
    {
        if (errno != EINTR)
        {
            perror("sem_wait hatasi");
            exit(EXIT_FAILURE);
        }
    }
}

// Filozofun yemek yediğini bildiren yardımcı fonksiyon
void eat(int id)
{
    printf("Filozof %d yemek yedi.\n", id);
}

// Her filozof thread'inin çalıştıracağı fonksiyon
void *philos(void *arg)
{
    // Main tarafından gönderilen filozof numarasını al.
    int ph = *(int *)arg;

    // Filozofun sol ve sağ çubuk indeksleri
    int left = ph;
    int right = (ph + 1) % PHILOSOPHER_COUNT;

    printf("Filozof %d yemek istiyor.\n", ph);

    // En fazla 4 filozof çubuk toplamayı deneyebilir.
    // Böylece beş filozofun aynı anda birer çubuk alarak
    // dairesel biçimde birbirini beklemesi engellenir.
    waitSemaphore(&room);

    // Önce sol çubuğu al.
    printf("Filozof %d solundaki cubugu almak istiyor.\n", ph);
    waitSemaphore(&chopstick[left]);
    printf("Filozof %d solundaki cubugu aldi.\n", ph);

    // Ardından sağ çubuğu al.
    printf("Filozof %d sagindaki cubugu almak istiyor.\n", ph);
    waitSemaphore(&chopstick[right]);
    printf("Filozof %d sagindaki cubugu aldi.\n", ph);

    // Filozof iki çubuğu da aldığı için yemek yiyebilir.
    eat(ph);
    sleep(2);
    printf("Filozof %d yemegini bitirdi.\n", ph);

    // Önce sağ, ardından sol çubuğu serbest bırak.
    printf("Filozof %d sagindaki cubugu birakti.\n", ph);
    sem_post(&chopstick[right]);

    printf("Filozof %d solundaki cubugu birakti.\n", ph);
    sem_post(&chopstick[left]);

    // Başka bir filozofun çubuk aramasına izin ver.
    sem_post(&room);

    return NULL;
}

int main(void)
{
    // Filozofların numaraları
    int ids[PHILOSOPHER_COUNT];

    // Her filozofun thread tanımlayıcısı
    pthread_t threads[PHILOSOPHER_COUNT];

    // Her çubuğu başlangıç değeri 1 olan Semaphore ile koru.
    for (int i = 0; i < PHILOSOPHER_COUNT; i++)
    {
        if (sem_init(&chopstick[i], 0, 1) != 0)
        {
            perror("Cubuk Semaphore baslatma hatasi");
            // Daha önce başlatılmış Semaphore'ları temizle.
            for (int j = 0; j < i; j++)
                sem_destroy(&chopstick[j]);
            return 1;
        }
    }

    // En fazla dört filozofun aynı anda çubuk aramasına izin ver.
    if (sem_init(&room, 0, PHILOSOPHER_COUNT - 1) != 0)
    {
        perror("Room Semaphore baslatma hatasi");
        for (int i = 0; i < PHILOSOPHER_COUNT; i++)
            sem_destroy(&chopstick[i]);
        return 1;
    }

    // Beş filozof thread'ini oluştur.
    for (int i = 0; i < PHILOSOPHER_COUNT; i++)
    {
        ids[i] = i;
        int result = pthread_create(&threads[i], NULL, philos, &ids[i]);
        if (result != 0)
        {
            fprintf(stderr, "Thread olusturma hatasi: %s\n", strerror(result));
            // Çalışan thread'ler varken Semaphore'ları yok etme.
            // Process kapanırken sistem kaynakları serbest bırakılır.
            exit(EXIT_FAILURE);
        }
    }

    // Bütün filozofların yemeklerini bitirmesini bekle.
    for (int i = 0; i < PHILOSOPHER_COUNT; i++)
    {
        int result = pthread_join(threads[i], NULL);
        if (result != 0)
        {
            fprintf(stderr, "Thread bekleme hatasi: %s\n", strerror(result));
            exit(EXIT_FAILURE);
        }
    }

    // Çubuk Semaphore'larını temizle.
    for (int i = 0; i < PHILOSOPHER_COUNT; i++)
        sem_destroy(&chopstick[i]);

    // Giriş izni Semaphore'unu temizle.
    sem_destroy(&room);

    printf("\nTum filozoflar yemeklerini tamamladi.\n");
    return 0;
}

//Bu uygulamada beş filozof ve beş yemek çubuğumuz var. Her filozofun yemek yiyebilmek için hem sağ hem de sol çubuğu alması gerekiyor.
//Çubuklar ortak kaynaklar olduğu için her birini Semaphore kullanarak koruyoruz.
//Ancak bütün filozofların aynı anda sol çubuklarını alması durumunda her biri sağ çubuğu bekleyebilir.
//Böylece hiçbir filozof ilerleyemez ve Deadlock meydana gelir.
//Bunu engellemek için ek bir Semaphore kullanıyoruz. Bu Semaphore sayesinde aynı anda en fazla dört filozof çubuk almaya çalışabiliyor.
//Filozof yemek yedikten sonra çubuklarını ve giriş iznini bırakıyor. Böylece diğer filozoflar da yemek yiyebiliyor.