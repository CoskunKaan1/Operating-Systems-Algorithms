
#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <unistd.h>     // POSIX sistem fonksiyonları
#include <pthread.h>    // Thread ve Mutex fonksiyonları

	// Önceki örneğin for loop'la yapılmış hali.

// Bütün thread'lerin ortak kullandığı global değişken
int mails = 0;

// Paylaşılan değişkeni koruyacak Mutex
pthread_mutex_t mutex;

// Her thread'in çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Her thread 10 milyon defa döngüye girer.
    for (int i = 0; i < 10000000; i++)
    {
        // Kritik bölgeye girmeden önce Mutex kilidini al.
        pthread_mutex_lock(&mutex);

        // KRİTİK BÖLGE
        // Aynı anda yalnızca bir thread artırma yapabilir.
        mails++;

        // Kritik bölgeden çıkarken kilidi serbest bırak.
        pthread_mutex_unlock(&mutex);
    }

    // Thread'in çalışması tamamlanır.
    return NULL;
}

int main()
{
    // Dört thread'in kimliklerini tutan dizi
    pthread_t th[4];

    // Mutex kullanıma hazırlanır.
    pthread_mutex_init(&mutex, NULL);

    // BİRİNCİ DÖNGÜ: THREAD OLUŞTURMA
    for (int i = 0; i < 4; i++)
    {
        // th[i] için yeni bir thread oluştur.
        // Her thread aynı routine() fonksiyonunu çalıştırır.
        pthread_create(&th[i], NULL, routine, NULL);

        // Oluşturma işlemi sonrasında mesaj yazdır.
        printf("Thread %d has started\n", i);
    }

    // İKİNCİ DÖNGÜ: THREAD'LERİN BİTMESİNİ BEKLE
    for (int i = 0; i < 4; i++)
    {
        // th[i] tamamlanana kadar main thread bekler.
        pthread_join(th[i], NULL);

        // Thread'in tamamlandığını göster.
        printf("Thread %d has finished execution\n", i);
    }

    // Bütün thread'ler tamamlandığı için Mutex temizlenir.
    pthread_mutex_destroy(&mutex);

	// SLAYT 8

    // Beklenen sonuç:
    // 4 thread x 10.000.000 = 40.000.000
    printf("Number of mails: %d\n", mails);

    return 0;
}
