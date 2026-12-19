#include <stdio.h>      // printf(), sprintf(), fopen()
#include <stdlib.h>     // rand(), srand(), exit()
#include <unistd.h>     // fork(), getpid()
#include <sys/wait.h>   // waitpid()
#include <sys/types.h>  // pid_t

// Ağacın en altındaki yaprak süreçlerin fonksiyonu
void yaprak()
{

    // Bir Parent Process iki Child Process oluşturuyor.
    // Bu çocuklar da kendi çocuklarını oluşturuyor. Bu şekilde süreç sayısı artıyor. Bu örnekte üç seviyelik dallanma olacak.
    // Ağacın en altında artık yeni süreç oluşturulmuyor. Bunun yerine her yaprak süreç rastgele bir sayı üretiyor,
    // kendi PID değeriyle oluşturduğu dosyaya kaydediyor.
    // 

    // 2. SLAYT

    char dosya_isim[20];

    // Dosya adını process'in PID değeriyle oluştur.
    // Örneğin: 2451.txt
    sprintf(dosya_isim, "%d.txt", getpid());

    // Dosyayı yazma modunda aç veya oluştur.
    FILE *fp = fopen(dosya_isim, "w");

    if (fp == NULL) {
        perror("File open failed");
        exit(1);
    }

    // Her process için rastgele sayı üretecini başlat.
    srand(getpid());

    // 0 ile 99 arasında rastgele sayı üret
    // ve dosyaya yaz.
    fprintf(fp, "%d", rand() % 100);

    // Dosyayı kapat.
    fclose(fp);
}

// Parent Process'in çocuklardan gelen verileri
// toplayacağı fonksiyon
void ata(pid_t pid1, pid_t pid2)
{
    char dosya_isim1[20];
    char dosya_isim2[20];
    char dosya_isim3[20];

    // İlk Child Process'in dosya adını oluştur.
    sprintf(dosya_isim1, "%d.txt", pid1);

    // İkinci Child Process'in dosya adını oluştur.
    sprintf(dosya_isim2, "%d.txt", pid2);

    // Child Process'lerin dosyalarını okuma modunda aç.
    FILE *fp1 = fopen(dosya_isim1, "r");
    FILE *fp2 = fopen(dosya_isim2, "r");

    if (fp1 == NULL || fp2 == NULL) {
        perror("Child file open failed");
        exit(1);
    }

    int sol, sag;

    // İlk dosyadaki sayıyı oku.
    fscanf(fp1, "%d", &sol);

    // İkinci dosyadaki sayıyı oku.
    fscanf(fp2, "%d", &sag);

    // Okuma işlemleri tamamlandı.
    fclose(fp1);
    fclose(fp2);

    // Parent Process'in kendi dosya adını oluştur.
    sprintf(dosya_isim3, "%d.txt", getpid());

    // Parent Process'in sonuç dosyasını aç.
    FILE *fp3 = fopen(dosya_isim3, "w");

    if (fp3 == NULL) {
        perror("Parent file open failed");
        exit(1);
    }

    // İki Child Process'ten gelen değerleri topla.
    fprintf(fp3, "%d", sol + sag);

    printf("Parent %d: %d + %d = %d\n",
           getpid(), sol, sag, sol + sag);

    // Sonucu kaydet ve dosyayı kapat.
    fclose(fp3);
}

// Recursive (özyinelemeli) Process Tree fonksiyonu
void agac_olustur(int yukseklik)
{
    // Yaprak seviyesine ulaşıldıysa
    // yeni process oluşturulmaz.
    if (yukseklik == 0) {
        yaprak();
        return;
    }

    pid_t pid1, pid2;

    // Birinci Child Process oluşturulur.
    pid1 = fork();

    if (pid1 == -1) {
        perror("First fork failed");
        exit(1);
    }

    if (pid1 == 0) {
        // Birinci Child Process
        // Bir alt seviyede aynı fonksiyonu çağırır.
        agac_olustur(yukseklik - 1);
        return;
    }

    // Yalnızca Parent buraya ulaşır.
    // İkinci Child Process oluşturulur.
    pid2 = fork();

    if (pid2 == -1) {
        perror("Second fork failed");
        exit(1);
    }

    if (pid2 == 0) {
        // İkinci Child Process
        agac_olustur(yukseklik - 1);
        return;
    }

    // Parent her iki Child'ın tamamlanmasını bekler.
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    printf("Parent process: %d, c1: %d, c2: %d\n",
           getpid(), pid1, pid2);

    // Child'ların oluşturduğu sonuçları topla.
    ata(pid1, pid2);
}

int main()
{
    // Yüksekliği 3 olan Process Tree oluştur.
    agac_olustur(3);

    return 0;
}
