// 3. SLAYT


#include <stdio.h>      // printf() fonksiyonu
#include <stdlib.h>     // Genel yardımcı fonksiyonlar
#include <unistd.h>     // fork(), getpid(), sleep()
#include <sys/wait.h>   // wait() fonksiyonu
#include <sys/types.h>  // Process ile ilgili veri türleri

int main()
{

    // 
    // 
    // 
    // 
    // 
    // 
    // 


    // Başlangıçta x değişkeninin değeri 2'dir.
    int x = 2;

    // fork() ile yeni bir Child Process oluşturulur.
    int pid = fork();

    // fork() başarısız olursa -1 döndürür.
    if (pid == -1) {
        perror("Fork failed");
        return 1;
    }

    if (pid == 0) {

        // Bu blok yalnızca Child Process tarafından çalıştırılır.

        // Child kendi x değişkenini 1 artırır.
        x++;
    }

    // Parent ve Child 2 saniye bekler.
    sleep(2);

    // Her process kendi x değerini ekrana yazdırır.
    printf("Value of x: %d\n", x);

    // Her process kendi PID değerini ekrana yazdırır.
    printf("Process ID: %d\n", getpid());

    if (pid != 0) {

        // Parent, Child Process'in tamamlanmasını bekler.
        wait(NULL);
    }

    return 0;
}
