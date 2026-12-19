
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <stdio.h>      // printf(), fprintf()
#include <unistd.h>     // sleep() fonksiyonu
#include <pthread.h>    // Thread ve Mutex fonksiyonları

/*
// Bu uygulamada pthread_mutex_trylock() kullanıyoruz.
// Bu fonksiyonun farkı, kilit dolu olduğunda beklememesidir. Thread kilidi alamıyorsa hemen başka bir işlem yapabilir.

//Programımızda dört thread var. Hepsi aynı Mutex kilidini almaya çalışıyor.
// Kilidi alabilen thread bir saniye bekliyor ve daha sonra kilidi serbest bırakıyor.

// Ekranda bazı thread'lerin kilidi alabildiğini, bazılarının ise alamadığını görüyoruz.
// Burada hangi thread'in kilidi alacağı işletim sisteminin zamanlamasına bağlıdır. (Scheduling kısmı)

// EK NOT:pthread_mutex_lock() kullanıldığında thread'ler kilit serbest kalana kadar bekler.
// Dört thread'in her biri kilidi alıp bir saniye beklediği için toplam süre yaklaşık dört saniye olabilir.
// pthread_mutex_trylock() kullanıldığında ise kilidi alamayan thread'ler beklemeden çıkar.
// Thread'ler başlangıçta birbirine yakın zamanlarda kilidi denediğinde çoğunlukla yalnızca bir thread sleep(1) çalıştırır ve program yaklaşık 1 sn'de tamamlanır.
// Ancak bu süre ve kilidi alan thread sayısı garanti değildir.

    *SLAYT 1*
    
=========================================================
*/

// Bütün thread'lerin ortak kullanacağı Mutex
pthread_mutex_t mutex;

// Thread'lerin çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Mutex kilidini almayı dene.
    // Kilit boşta ise 0 döndürür.
    // Kilit alınamazsa beklemeden hata kodu döndürür.


    if (pthread_mutex_trylock(&mutex) == 0)
    {
        // Mutex kilidi başarıyla alındı.
        printf("Got lock\n");

        // Kilidi alan thread 1 saniye işlem yapar.
        sleep(1);

        // İşlem tamamlandıktan sonra Mutex serbest bırakılır.
        pthread_mutex_unlock(&mutex);
    }
    else
    {
        // Mutex alınamadı.
        // Thread beklemeden bu bölüme geçer.
        printf("Didnt get lock\n");
    }

    // Thread çalışmasını tamamlar.
    return NULL;
}

int main()
{
    // Dört thread'in kimliğini saklayacak dizi
    pthread_t th[4];

    // Mutex kullanıma hazırlanır.
    if (pthread_mutex_init(&mutex, NULL) != 0)
    {
        fprintf(stderr, "Mutex initialization failed\n");
        return 1;
    }

    // Oluşturulan thread sayısını takip eder.
    int created = 0;

    // Dört thread oluşturulur.
    for (int i = 0; i < 4; i++)
    {
        // Her thread aynı routine() fonksiyonunu çalıştırır.
        if (pthread_create(&th[i], NULL, routine, NULL) != 0)
        {
            fprintf(stderr, "Failed to create thread\n");
            break;
        }

        created++;
    }

    // Başarıyla oluşturulan thread'lerin bitmesi beklenir.
    for (int i = 0; i < created; i++)
    {
        if (pthread_join(th[i], NULL) != 0)
        {
            fprintf(stderr, "Failed to join thread\n");
            return 1;
        }
    }


    



    // Bütün thread'ler tamamlandıktan sonra Mutex temizlenir.
    pthread_mutex_destroy(&mutex);

    return 0;
}
