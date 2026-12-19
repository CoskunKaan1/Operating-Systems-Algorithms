
#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <pthread.h>    // Thread fonksiyonları

// İki thread tarafından ortak kullanılan global değişken
int mails = 0;

// Thread'lerin çalıştıracağı fonksiyon
void* routine(void* arg)
{
    // Her thread 100.000 defa döngüye girer.
    for (int i = 0; i < 100000; i++)
    {
        // Kritik bölge (Critical Section)
        // İki thread aynı değişkeni değiştirmeye çalışabilir.
        // Bu işlem atomic değildir! (Tek ve bölünemez işlem değildir!)
        mails++;
    }

    return NULL;
}

int main()
{

	// Race Condition, birden fazla thread'in ortak bir veriye eş zamanlı eriştiği ve programın sonucunun işlemlerin gerçekleşme sırasına bağlı hâle geldiği durumdur.
	// Bundan öncekilerinde bir thread bitip diğeri başlıyordu. Race condition'da sıra yok, o yüzden problem yaşanıyor.



    // İki thread tanımlanır.
    pthread_t t1, t2;

    // Birinci thread oluşturulur.
    pthread_create(&t1, NULL, routine, NULL);

    // İkinci thread oluşturulur.
    pthread_create(&t2, NULL, routine, NULL);

    // İki thread'in tamamlanması beklenir.
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    // Süreler çakışacak!!!


    // Beklenen matematiksel sonuç 200.000'dir. Ama birbirlerini beklemedikleri için 200.000 altında random bir sonuç verecektir. (Race Condition)
    printf("Number of mails: %d\n", mails);

    return 0;
}
