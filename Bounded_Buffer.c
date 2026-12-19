
#include <stdio.h>       // printf(), fprintf(), perror()
#include <stdlib.h>      // malloc(), free(), rand_r(), exit()
#include <pthread.h>     // Thread ve Mutex fonksiyonları
#include <semaphore.h>   // Semaphore fonksiyonları
#include <unistd.h>      // usleep()
#include <time.h>        // time()
#include <errno.h>       // EINTR hata kodu
#include <string.h>      // strerror()

/*
=========================================================
PROGRAMIN GENEL AÇIKLAMASI
=========================================================

Bounded-Buffer (Sınırlı Tampon):

Programda 2 Producer (Üretici) ve
2 Consumer (Tüketici) thread bulunmaktadır.

Producer thread'ler rastgele sayılar üretir
ve bu sayıları ortak Buffer'a yerleştirir.

Consumer thread'ler ise Buffer içerisindeki
sayıları alarak tüketir.

Buffer kapasitesi 5 olarak belirlenmiştir.

Bu nedenle Buffer içerisinde aynı anda
en fazla 5 ürün bulunabilir.

Programda iki Semaphore kullanılmaktadır:

1) emptySlots:
   Buffer içerisindeki boş alanları takip eder.
   Başlangıç değeri 5'tir.

2) fullSlots:
   Buffer içerisindeki dolu alanları takip eder.
   Başlangıç değeri 0'dır.

Producer, Buffer'a veri eklemeden önce
boş alan bulunmasını bekler.

Consumer, Buffer'dan veri almadan önce
tüketilecek ürün bulunmasını bekler.

Buffer'a erişim sırasında Mutex kullanılır.
Böylece birden fazla thread'in ortak verileri
aynı anda değiştirmesi engellenir.

Buffer dairesel kuyruk mantığıyla çalışır.

in  -> Yeni ürünün ekleneceği konumu tutar.
out -> Tüketilecek ürünün konumunu tutar.

Bu yapı FIFO (First In, First Out)
mantığıyla çalışır.

Her Producer 10 ürün üretir.
Toplam 20 ürün üretilir ve tüketilir.

Bütün thread'ler tamamlandığında program
kaynakları temizleyerek sonlanır.

=========================================================
*/

// Buffer'ın maksimum kapasitesi
#define BUFFER_SIZE 5

// Producer ve Consumer sayıları
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 2

// Her Producer'ın oluşturacağı ürün sayısı
#define ITEMS_PER_THREAD 10

// Toplam üretilmesi gereken ürün sayısı
#define TOTAL_ITEMS (NUM_PRODUCERS * ITEMS_PER_THREAD)

// Üretilen ürünlerin saklandığı ortak Buffer
int buffer[BUFFER_SIZE];

// Buffer'a yeni ürünün ekleneceği indeks
int in = 0;

// Buffer'dan ürünün alınacağı indeks
int out = 0;

// Ortak Buffer'ı koruyan Mutex
pthread_mutex_t bufferMutex;

// Boş alanları takip eden Semaphore
sem_t emptySlots;

// Dolu alanları takip eden Semaphore
sem_t fullSlots;

// Semaphore beklemesini güvenli gerçekleştiren fonksiyon
void waitSemaphore(sem_t *sem)
{
    // sem_wait() sinyal nedeniyle kesilirse yeniden dene.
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
void *producer(void *arg)
{
    // Thread'e gönderilen numarayı al.
    int id = *(int *)arg;

    // Artık ihtiyaç duyulmayan belleği serbest bırak.
    free(arg);

    // Her Producer için ayrı rastgele sayı durumu
    unsigned int seed =
        (unsigned int)time(NULL) ^ ((unsigned int)id + 1U) * 12345U;

    // Her Producer 10 ürün üretir.
    for (int i = 0; i < ITEMS_PER_THREAD; i++)
    {
        // 1 ile 100 arasında rastgele ürün oluştur.
        int item = rand_r(&seed) % 100 + 1;

        // Buffer'da boş yer bulunmasını bekle.
        // Buffer doluysa Producer burada bekler.
        waitSemaphore(&emptySlots);

        // Buffer'a güvenli erişim için Mutex'i kilitle.
        pthread_mutex_lock(&bufferMutex);

        // Üretilen ürünü in indeksine yerleştir.
        buffer[in] = item;

        // Ürün bilgisini terminale yazdır.
        printf("[P%d] Üretti: %d -> buffer[%d]\n",
               id, item, in);

        // in indeksini dairesel olarak ilerlet.
        // Son indeksten sonra tekrar 0'a dönülür.
        in = (in + 1) % BUFFER_SIZE;

        // Buffer üzerindeki Mutex kilidini bırak.
        pthread_mutex_unlock(&bufferMutex);

        // Yeni ürün eklendiği için dolu alan bildir.
        sem_post(&fullSlots);

        // Üretim işlemleri arasında kısa bekleme
        usleep(100000);
    }

    // Producer thread'i tamamlandı.
    return NULL;
}

// CONSUMER (TÜKETİCİ) FONKSİYONU
void *consumer(void *arg)
{
    // Thread'e gönderilen numarayı al.
    int id = *(int *)arg;

    // Ayrılan belleği serbest bırak.
    free(arg);

    // Her Consumer'ın tüketeceği ürün sayısı
    int itemsToConsume = TOTAL_ITEMS / NUM_CONSUMERS;

    // Ürün sayısı tam bölünmüyorsa kalan ürünleri
    // ilk Consumer'lar arasında paylaştır.
    if (id < TOTAL_ITEMS % NUM_CONSUMERS)
    {
        itemsToConsume++;
    }

    // Belirlenen sayıda ürün tüket.
    for (int i = 0; i < itemsToConsume; i++)
    {
        int item;

        // Buffer'da ürün olmasını bekle.
        // Buffer boşsa Consumer burada bekler.
        waitSemaphore(&fullSlots);

        // Ortak Buffer'a erişmek için Mutex'i kilitle.
        pthread_mutex_lock(&bufferMutex);

        // out indeksindeki ürünü Buffer'dan al.
        item = buffer[out];

        // Tüketilen ürünü terminale yazdır.
        printf("    [C%d] Tüketti: %d <- buffer[%d]\n",
               id, item, out);

        // out indeksini dairesel olarak ilerlet.
        out = (out + 1) % BUFFER_SIZE;

        // Ortak Buffer üzerindeki Mutex kilidini bırak.
        pthread_mutex_unlock(&bufferMutex);

        // Tüketilen ürünün yeri artık boş olduğu için
        // boş alan sayısını Semaphore ile bildir.
        sem_post(&emptySlots);

        // Tüketim işlemleri arasında kısa bekleme
        usleep(150000);
    }

    // Consumer thread'i tamamlandı.
    return NULL;
}

int main(void)
{
    // Producer thread'lerinin tanımlayıcıları
    pthread_t producers[NUM_PRODUCERS];

    // Consumer thread'lerinin tanımlayıcıları
    pthread_t consumers[NUM_CONSUMERS];

    // Buffer erişimini koruyan Mutex'i başlat.
    int result = pthread_mutex_init(&bufferMutex, NULL);

    if (result != 0)
    {
        fprintf(stderr, "Mutex hatasi: %s\n",
                strerror(result));
        return 1;
    }

    // Buffer başlangıçta tamamen boş olduğundan
    // emptySlots başlangıç değeri BUFFER_SIZE olur.
    if (sem_init(&emptySlots, 0, BUFFER_SIZE) != 0)
    {
        perror("emptySlots baslatilamadi");
        pthread_mutex_destroy(&bufferMutex);
        return 1;
    }

    // Başlangıçta hiç ürün bulunmadığından
    // fullSlots başlangıç değeri 0 olur.
    if (sem_init(&fullSlots, 0, 0) != 0)
    {
        perror("fullSlots baslatilamadi");
        sem_destroy(&emptySlots);
        pthread_mutex_destroy(&bufferMutex);
        return 1;
    }

    // Producer thread'lerini oluştur.
    for (int i = 0; i < NUM_PRODUCERS; i++)
    {
        // Her Producer için ayrı kimlik oluştur.
        int *id = malloc(sizeof(int));

        if (id == NULL)
        {
            perror("Producer bellek ayirma hatasi");
            exit(EXIT_FAILURE);
        }

        *id = i;

        // Producer thread'ini başlat.
        result = pthread_create(&producers[i], NULL,
                                producer, id);

        if (result != 0)
        {
            fprintf(stderr, "Producer hatasi: %s\n",
                    strerror(result));
            free(id);

            // Çalışan thread'ler varken senkronizasyon
            // nesneleri yok edilmeden program sonlandırılır.
            exit(EXIT_FAILURE);
        }
    }

    // Consumer thread'lerini oluştur.
    for (int i = 0; i < NUM_CONSUMERS; i++)
    {
        // Her Consumer için ayrı kimlik oluştur.
        int *id = malloc(sizeof(int));

        if (id == NULL)
        {
            perror("Consumer bellek ayirma hatasi");
            exit(EXIT_FAILURE);
        }

        *id = i;

        // Consumer thread'ini başlat.
        result = pthread_create(&consumers[i], NULL,
                                consumer, id);

        if (result != 0)
        {
            fprintf(stderr, "Consumer hatasi: %s\n",
                    strerror(result));
            free(id);
            exit(EXIT_FAILURE);
        }
    }

    // Bütün Producer thread'lerinin bitmesini bekle.
    for (int i = 0; i < NUM_PRODUCERS; i++)
    {
        result = pthread_join(producers[i], NULL);

        if (result != 0)
        {
            fprintf(stderr, "Producer join hatasi: %s\n",
                    strerror(result));
            exit(EXIT_FAILURE);
        }
    }

    // Bütün Consumer thread'lerinin bitmesini bekle.
    for (int i = 0; i < NUM_CONSUMERS; i++)
    {
        result = pthread_join(consumers[i], NULL);

        if (result != 0)
        {
            fprintf(stderr, "Consumer join hatasi: %s\n",
                    strerror(result));
            exit(EXIT_FAILURE);
        }
    }

    // Bütün thread'ler tamamlandıktan sonra
    // kullanılan Mutex ve Semaphore'ları temizle.
    pthread_mutex_destroy(&bufferMutex);
    sem_destroy(&emptySlots);
    sem_destroy(&fullSlots);

    // Programın başarıyla tamamlandığını bildir.
    printf("\nTum uretim (%d) ve tuketim (%d) tamamlandi.\n",
           TOTAL_ITEMS, TOTAL_ITEMS);

    return 0;
}


// Bu programda iki Producer ve iki Consumer thread oluşturuyoruz. Producer'lar rastgele sayılar üretip ortak Buffer'a ekliyor.
// Consumer'lar ise bu sayıları Buffer'dan alıyor. Buffer kapasitemiz beş olduğu için aynı anda en fazla beş ürün saklayabiliyoruz.
//Buffer dolduğunda Producer beklemek zorunda kalıyor. Buffer boş olduğunda ise Consumer bekliyor.
//Boş ve dolu alanları iki ayrı Semaphore ile kontrol ediyoruz.
//Ayrıca birden fazla thread'in Buffer indekslerini aynı anda değiştirmesini engellemek için Mutex kullanıyoruz.
//Buffer'ımız dairesel kuyruk mantığıyla çalışıyor. Yani indeksler son konuma ulaştıktan sonra tekrar başa dönüyor.
//Bu sayede üretilen ürünler FIFO prensibine göre tüketiliyor.