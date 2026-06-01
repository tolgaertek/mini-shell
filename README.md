# Sistem Programlama Projesi - Mini Unix Shell



## Amaç
Bu projenin temel amacı, POSIX/Linux API kullanılarak sistem seviyesinde process (süreç) yönetimi, süreçler arası iletişim (IPC - Inter-Process Communication), multithreading ve senkronizasyon kavramlarının pratik olarak uygulanmasıdır. Kullanıcıdan alınan girdileri ayrıştıran, foreground ve background süreçleri yönetebilen, pipe (`|`) operatörü ile komutları birbirine bağlayan ve eşzamanlı (concurrent) loglama yapabilen mini bir Unix shell geliştirilmesi hedeflenmiştir.

## Tasarım
Sistem modüler bir mimariyle tasarlanmıştır ve şu bileşenlerden oluşur:
1. **Parser Modülü (`parser.c`):** Kullanıcı girdisini okur ve `strtok` kullanarak argümanları NULL-terminated bir diziye çevirir.
2. **Execute Modülü (`execute.c`):** Built-in komutları (`cd`, `exit`, `history`) ana süreçte işler. Sistem komutları için `fork()` ile alt süreçler oluşturur. Pipe işlemleri için girdi/çıktı yönlendirmelerini (file descriptor manipülasyonu) yapar. Performans metriklerini hesaplar.
3. **Logger Modülü (`logger.c`):** Loglama I/O işlemlerinin ana shell akışını yavaşlatmasını engellemek amacıyla "Producer-Consumer" (Üretici-Tüketici) modeli ile tasarlanmıştır. Ana süreç üretici olarak log mesajlarını ortak bir FIFO kuyruğuna yazar, arka planda çalışan Logger Thread ise bu mesajları okuyup `shell.log` dosyasına kaydeder.
4. **History Yapısı:** Son 10 komut, dinamik bellek yönetimi (strdup/free) ve kaydırmalı dizi mantığıyla bellekte tutulur.

## Kullanılan Sistem Programlama Kavramları
* **Process Management (Süreç Yönetimi):** `fork()`, `execvp()`, `waitpid()`, `exit()`.
* **Sinyal İşleme (Signal Handling):** Arka plan (background) süreçlerinin zombi (zombie) process olarak kalmasını engellemek amacıyla `SIGCHLD` sinyali asenkron olarak yakalanmış ve `waitpid` fonksiyonu `WNOHANG` bayrağı ile kullanılmıştır.
* **Süreçler Arası İletişim (IPC):** Tek seviyeli pipe desteği için isimsiz boru hatları (`pipe()`) oluşturulmuş, `dup2()` ile standart girdi (`STDIN_FILENO`) ve standart çıktı (`STDOUT_FILENO`) yönlendirmeleri gerçekleştirilmiştir.
* **Multithreading (POSIX Threads):** Loglama işlemlerini arka planda asenkron yürütmek için `pthread_create()` ve `pthread_join()` kullanılmıştır.
* **Senkronizasyon (Synchronization):** Log kuyruğuna eşzamanlı erişimde "Race Condition" oluşumunu engellemek için `pthread_mutex_t` (Mutex) kullanılmıştır. Ayrıca CPU döngü israfını (busy-waiting) önlemek adına thread'i uyutmak/uyandırmak için `pthread_cond_t` (Condition Variable) mekanizması sisteme entegre edilmiştir.
* **POSIX API ve Hata Yönetimi:** Hata durumlarında shell'in çökmesini engellemek için `perror()` ve dönüş değeri kontrolleri sıkı bir şekilde uygulanmıştır.

## Çalıştırma Adımları
Projeyi derlemek ve çalıştırmak için terminal ortamında aşağıdaki komutlar sırasıyla çalıştırılmalıdır:

1. Derleme işlemi için: `make`
2. Shell'i başlatmak için: `./minishell`
3. Temizleme işlemi (obj/log dosyalarını silmek) için: `make clean`

## Testler
Aşağıdaki senaryolar proje üzerinde test edilmiş ve başarılı sonuçlar alınmıştır:
* **Foreground Process:** `ls -l`, `pwd` gibi standart komutların başarılı icrası. İşlem süresi (I/O gecikmesi) log dosyasına yazdırılmıştır.
* **Background Process:** `sleep 5 &` komutu verilerek shell'in bloke olmadan yeni komut almaya devam ettiği ve 5 saniye sonra `SIGCHLD` ile sürecin başarıyla temizlendiği gözlemlenmiştir.
* **Pipe Desteği:** `ls -l | grep .c` komutu verilmiş, iki farklı child process oluşturularak stdout ve stdin yönlendirmelerinin kusursuz çalıştığı doğrulanmıştır.
* **Built-in Komutlar ve History:** `cd` ile dizin değiştirilmiş, geçersiz dizinlerde uygun hata (`perror`) fırlatılmış, `history` komutu ile son 10 komutun korunduğu görülmüştür.
* **Loglama:** Farklı süreçlerden gelen mesajların, işlem sürelerinin ve PID numaralarının Thread ve Mutex garantisiyle güvenli bir şekilde `shell.log` dosyasına yazıldığı tespit edilmiştir.

## Karşılaşılan Problemler
1. **String Parçalama ve History Uyuşmazlığı:** `strtok` fonksiyonunun orijinal girdi stringini mutasyona uğratması (`\0` eklemesi), komutların history'ye eksik kaydedilmesine sebep oldu. Bu sorun, komut parçalanmadan önce `strdup()` ile bellekte bir kopyası oluşturularak çözüldü.
2. **Zombie Process Oluşumu:** Arka planda (`&`) çalıştırılan süreçler tamamlandığında kernel tarafından tutulmaya devam ediyordu. Bunu çözmek için `main.c` içerisinde asenkron çalışan bir `sigchld_handler` yazıldı.
3. **Senkronizasyon Kaynaklı Deadlock İhtimali:** Logger thread ile ana sürecin haberleşmesi sırasında condition variable yanlış kullanımından kaynaklı olası kilitlenmeleri önlemek için, çıkış anında (`stop_logger`) `pthread_cond_broadcast` fonksiyonu kullanılarak bekleyen thread'in güvenli bir şekilde uyanması ve sonlanması sağlandı.

