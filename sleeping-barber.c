#include <stdio.h>       // printf()
#include <pthread.h>     // Thread ve Mutex fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları
#include <unistd.h>      // sleep(), usleep()

/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Sleeping Barber (Uyuyan Berber):

Programda 1 berber ve 8 müşteri bulunmaktadır.

Berberin dükkânında 3 bekleme koltuğu vardır.

Her müşteri ayrı bir thread ile temsil edilir.
Berber de ayrı bir thread olarak çalışır.

Müşteri yoksa berber Semaphore üzerinde bekler.
Bu durum berberin uyumasını temsil eder.

Bir müşteri geldiğinde boş koltuk varsa
bekleme kuyruğuna katılır ve berbere
yeni müşteri olduğunu bildirir.

Berber müşteriyi kuyruktan alır ve tıraş eder.

Bekleme koltukları doluysa gelen müşteri
dükkândan ayrılır.

Mutex, müşteri kuyruğuna aynı anda birden
fazla thread'in müdahale etmesini önler.

Semaphore ise müşteri yokken berberi
bekletmek ve tıraşın tamamlandığını
müşteriye bildirmek için kullanılır.

Program, bütün müşteriler işlemlerini
tamamladığında veya ayrıldığında sonlanır.

=========================================================
*/

#define CUSTOMER_COUNT 8
#define CHAIRS 3

// Bekleyen müşterilerin numaraları
int queue[CHAIRS];

// Kuyruğa ekleme ve kuyruktan çıkarma indeksleri
int in = 0;
int out = 0;

// Bekleyen müşteri sayısı
int waiting = 0;

// Yeni müşteri kabulünün tamamlanma durumu
int closing = 0;

// Ortak kuyruğu koruyan Mutex
pthread_mutex_t mutex;

// Bekleyen müşteri sayısını haber veren Semaphore
sem_t customers;

// Her müşterinin tıraşının bittiğini bildiren Semaphore
sem_t finished[CUSTOMER_COUNT];

// BERBER THREAD'İ
void* barber(void* arg)
{
    while (1)
    {
        // Müşteri yoksa berber burada uyur.
        sem_wait(&customers);

        // Kuyruğa güvenli erişim sağla.
        pthread_mutex_lock(&mutex);

        // Dükkân kapanıyor ve müşteri kalmadıysa çık.
        if (closing && waiting == 0)
        {
            pthread_mutex_unlock(&mutex);
            break;
        }

        // Sıradaki müşteriyi kuyruktan al.
        int id = queue[out];

        // Dairesel kuyrukta ilerle.
        out = (out + 1) % CHAIRS;

        // Bekleyen müşteri sayısını azalt.
        waiting--;

        printf("Berber müşteri %d'yi çağırdı. "
               "Bekleyen: %d\n", id, waiting);

        // Kuyruk işlemi tamamlandı, Mutex'i bırak.
        pthread_mutex_unlock(&mutex);

        // Tıraş işlemini simüle et.
        printf("Berber müşteri %d'yi tıraş ediyor.\n", id);
        sleep(1);

        printf("Müşteri %d'nin tıraşı bitti.\n", id);

        // İlgili müşteriye tıraşının bittiğini bildir.
        sem_post(&finished[id]);
    }

    printf("Berber dükkânı kapattı.\n");

    return NULL;
}

// MÜŞTERİ THREAD'İ
void* customer(void* arg)
{
    // Müşteri numarasını al.
    int id = *(int*)arg;

    // Müşteri dükkâna geldi.
    printf("Müşteri %d dükkâna geldi.\n", id);

    // Bekleme koltuklarına güvenli erişim sağla.
    pthread_mutex_lock(&mutex);

    // Bütün bekleme koltukları dolu mu?
    if (waiting == CHAIRS)
    {
        printf("Müşteri %d yer bulamadı ve ayrıldı.\n",
               id);

        pthread_mutex_unlock(&mutex);
        return NULL;
    }

    // Müşteriyi bekleme kuyruğuna ekle.
    queue[in] = id;

    // Dairesel kuyrukta ilerle.
    in = (in + 1) % CHAIRS;

    waiting++;

    printf("Müşteri %d beklemeye başladı. "
           "Bekleyen: %d\n", id, waiting);

    // Kuyruk üzerindeki kilidi bırak.
    pthread_mutex_unlock(&mutex);

    // Berbere yeni müşteri olduğunu bildir.
    sem_post(&customers);

    // Kendi tıraşı tamamlanana kadar bekle.
    sem_wait(&finished[id]);

    printf("Müşteri %d dükkândan ayrıldı.\n", id);

    return NULL;
}

int main()
{
    pthread_t barberThread;
    pthread_t customerThreads[CUSTOMER_COUNT];

    int ids[CUSTOMER_COUNT];

    // Mutex'i başlat.
    pthread_mutex_init(&mutex, NULL);

    // Başlangıçta müşteri yok.
    sem_init(&customers, 0, 0);

    // Başlangıçta hiçbir müşterinin tıraşı bitmedi.
    for (int i = 0; i < CUSTOMER_COUNT; i++)
    {
        sem_init(&finished[i], 0, 0);
    }

    // Berber thread'ini oluştur.
    pthread_create(&barberThread, NULL, barber, NULL);

    // Müşteri thread'lerini oluştur.
    for (int i = 0; i < CUSTOMER_COUNT; i++)
    {
        ids[i] = i;

        pthread_create(&customerThreads[i],
                       NULL, customer, &ids[i]);

        // Müşterilerin farklı zamanlarda gelmesini sağla.
        usleep(150000);
    }

    // Bütün müşterilerin tamamlanmasını bekle.
    for (int i = 0; i < CUSTOMER_COUNT; i++)
    {
        pthread_join(customerThreads[i], NULL);
    }

    // Artık yeni müşteri gelmeyecek.
    pthread_mutex_lock(&mutex);
    closing = 1;
    pthread_mutex_unlock(&mutex);

    // Berber uyuyorsa uyandırıp kapanışı bildir.
    sem_post(&customers);

    // Berberin tamamlanmasını bekle.
    pthread_join(barberThread, NULL);

    // Kaynakları temizle.
    sem_destroy(&customers);

    for (int i = 0; i < CUSTOMER_COUNT; i++)
    {
        sem_destroy(&finished[i]);
    }

    pthread_mutex_destroy(&mutex);

    return 0;
}
