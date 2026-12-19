// 4. SLAYT


#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <unistd.h>     // sleep() fonksiyonu
#include <pthread.h>    // Thread fonksiyonları

// Thread'lerin çalıştıracağı fonksiyon
void* routine(void* arg)
{

	// Process = iş yeri. Thread'ler = İş yerindeki çalışanlar
	// Hepsi aynı iş yerinin kaynaklarını kullanır ancak farklı görevleri yerine getirebilirler.
	//
	//
	//





    // Thread çalışmaya başladığında mesaj yazdırır.
    printf("Test from threads\n");

    // Çalışan thread 3 saniye bekler.
	// Sadece çağrıyı yapan thread'i etkiler.
    sleep(3);

    // 5. SLAYT

    // Bekleme tamamlandıktan sonra mesaj yazdırır.
    printf("Ending thread\n");

    // Thread fonksiyonu sonlandırılır.
	// Thread'in çalışması tamamlandığında bir sonuç döndürmeye gerek yok.
    return NULL;
}

int main()
{
    // İki ayrı thread değişkeni tanımlanır.
    pthread_t t1, t2;

    // Birinci thread oluşturulur.
    // t1 thread'i routine() fonksiyonunu çalıştırır.
    pthread_create(&t1, NULL, routine, NULL);
	
    // İkinci thread oluşturulur.
    // t2 de aynı routine() fonksiyonunu çalıştırır.
    pthread_create(&t2, NULL, routine, NULL);

	// NOT: İki thread'in aynı fonksiyonu çalıştırması, tek bir thread'in iki kez çalıştırılması anlamına gelmez.
	// Bunlar iki ayrı yürütme birimidir.


    // Main thread, t1'in tamamlanmasını bekler.
    pthread_join(t1, NULL);

    // Main thread, t2'nin tamamlanmasını bekler.
    pthread_join(t2, NULL);

    // 6. SLAYT

	// ÖZET: Main Thread iki tane çalışan oluşturuyor. Sonra bu çalışanların işlerini bitirmelerini bekliyor.
	// İkisi de tamamlandığında Main Thread kendi işini sonlandırıyor.

    return 0;
}
