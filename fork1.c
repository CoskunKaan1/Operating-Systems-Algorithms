// 1. SLAYT


#include <stdio.h>    // printf() fonksiyonu
#include <stdlib.h>   // Genel yardımcı fonksiyonlar
#include <unistd.h>   // fork(), getpid()
#include <sys/wait.h> // wait() fonksiyonu

int main()
{

        // 1) Şu anda bir C programı çalıştırıyoruz. İşletim sistemi bu programı yürütmek için bir process oluşturuyor.
        // Biz fork() kullandığımızda mevcut process'in yanında ikinci bir process oluşturmuş oluyoruz.
        // 2) Artık iki process var. Bunlardan biri Parent, diğeri Child
        // İkisi de aynı programın kodunu kullanıyor ancak farklı process kimliklerine sahipler. (PID)
        // 3) Program hangi proseste olduğunu anlamak için fork() fonksiyonu dönüş değerini kullanıyor.
        // 4) wait(NULL) komutu Parent'ın Child tamamlanana kadar beklemesini sağlıyor.
        // Böylece Child işlemlerini bitirdikten sonra Parent devam edebiliyor.

       
        int pid;

        // fork() yeni bir Child Process oluşturur.
        // Parent ve Child farklı dönüş değerleri alır.
        pid = fork();

        // fork() başarısız olursa -1 döndürür.
        if (pid == -1)
        {
                perror("Fork failed");
                return 1;
        }

        if (pid > 0)
        {

                // Parent Process bu bölüme girer.
                // pid değişkeninde Child'ın PID değeri vardır.

                // Parent'lar Child'ların tamamlanmasını bekler.
                wait(NULL);

                // Parent Process'in kendi PID değerini göster.
                printf("Parent Process ID: %d\n", getpid());

                // Parent'ın oluşturduğu Child'ın PID değerini göster.
                printf("Child Process ID: %d\n", pid);
        }
        else if (pid == 0)
        {

                // Child Process bu bölüme girer.
                // Child için fork() dönüş değeri 0'dır.

                // Child'ın kendi PID değerini göster.
                printf("Child Process ID: %d\n", getpid());

                // Child'ın fork() dönüş değerini göster.
                printf("Fork return value: %d\n", pid);
        }

        return 0;
}
