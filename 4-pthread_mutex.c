
#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <unistd.h>     // POSIX sistem fonksiyonları
#include <pthread.h>    // Thread ve Mutex fonksiyonları

// Thread'lerin ortak kullandığı global değişken
int mails = 0;

// Mutex değişkeni tanımlanır.
pthread_mutex_t mutex;

// Bütün thread'lerin çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Her thread 10 milyon artırma işlemi yapacak.
    for (int i = 0; i < 10000000; i++)
    {
        // Mutex kilidini almaya çalış.
        // Kilit başka thread'deyse burada bekle.
        pthread_mutex_lock(&mutex);

        // KRİTİK BÖLGE (Critical Section)
        // Aynı anda yalnızca bir thread çalışabilir.
        mails++;

        // İşlem tamamlandıktan sonra kilidi bırak.
        pthread_mutex_unlock(&mutex);
    }

    // Thread çalışmasını tamamlar.
    return NULL;
}

int main()
{
    // Dört thread tanımlanır.
    pthread_t t1, t2, t3, t4;

    // Mutex kullanıma hazırlanır.
    pthread_mutex_init(&mutex, NULL);

    // Dört thread oluşturulur.
    // Hepsi aynı routine() fonksiyonunu çalıştırır.
    pthread_create(&t1, NULL, routine, NULL);
    pthread_create(&t2, NULL, routine, NULL);
    pthread_create(&t3, NULL, routine, NULL);
    pthread_create(&t4, NULL, routine, NULL);

    // Main thread, bütün thread'lerin
    // tamamlanmasını bekler.
	// Böylelikle arttırma işlemleri tamamlanır.
	// Mutex temizlenir
	// Son mails değeri ekrana yazdırılır.
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);
    pthread_join(t4, NULL);

	// Bütün thread'ler aynı Mutex'i kullandığı için bu işlem aynı anda iki thread tarafından yürütülemez.

    // Bütün thread'ler bittiği için
    // Mutex artık kullanılmıyor ve temizlenebilir.
	// Hep kapatılır. return 0; gibi...
    pthread_mutex_destroy(&mutex);

	// İŞLEM SIRASI:
	// Thread Mutex kilidini almak ister.
	// Kilit boşta ise kritik bölgeye girer.
	// mails++ işlemini gerçekleştirir.
	// Mutex kilidini serbest bırakır.
	// 1. Bekleyen başka bir thread kilidi alabilir.


    // Beklenen sonuç:
    // 4 thread x 10.000.000 = 40.000.000
	// Mutex'ten dolayı sıra sıra çalışacaklar.
    printf("Number of mails: %d\n", mails);

	// SLAYT 7

    return 0;
}
