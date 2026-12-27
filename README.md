# Sıralama Algoritmaları Performans Karşılaştırması

Yedi sıralama algoritmasını aynı veriler üzerinde çalıştırıp süre, karşılaştırma, eleman atama ve özyineleme derinliği açısından karşılaştıran C programı.

Gazi Üniversitesi, BMT317 Algoritmalar dersi çalışması.

## Deney

- **Algoritmalar:** Selection, Insertion, Bubble, Shell, Quick, Merge, Heap
- **Veri tipleri:** rastgele, sıralı, ters sıralı, neredeyse sıralı
- **Boyutlar:** 100, 1.000, 5.000, 10.000, 50.000, 100.000
- **Yöntem:** Her test bir ısınma çalıştırmasından sonra 5 kez tekrarlanır, ortalama ve standart sapma kaydedilir. Her sonucun doğru sıralandığı denetlenir. Sabit tohum (2026) sayesinde aynı ortamda aynı veriler üretilir.

## Sonuç: 50.000 rastgele eleman

| Algoritma | Süre (ms) | Karşılaştırma | Atama |
|---|---:|---:|---:|
| Quick | 3,64 | 933.814 | 1.680.660 |
| Merge | 5,02 | 718.252 | 1.568.928 |
| Shell | 6,67 | 1.905.115 | 2.630.690 |
| Heap | 7,09 | 1.409.255 | 2.211.213 |
| Insertion | 922,47 | 629.976.059 | 630.026.068 |
| Selection | 1.051,04 | 1.249.975.000 | 149.967 |
| Bubble | 3.960,31 | 1.249.924.279 | 1.889.778.210 |

Rastgele veride Quick Sort, Bubble Sort'tan yaklaşık 1.000 kat hızlıdır. Veri zaten sıralıysa tablo değişir: aynı boyutta Bubble 0,05 ms, Insertion 0,09 ms ile en hızlılar olur.

100.000 elemanlı testlerin sonuçları da `deney_sonuclari.csv` dosyasındadır. Bu boyutta bazı sürelerin standart sapması yüksektir (rastgele veride Bubble 30,1 ± 12,6 sn), bu yüzden süreler 50.000 eleman üzerinden karşılaştırılmıştır.

Ölçüm ortamı: GCC 13.1.0, optimizasyon kapalı (`-O0`), `QueryPerformanceCounter`. Ayrıntılar `deney_ortami.txt` dosyasındadır.

## Derleme ve çalıştırma

```
gcc main.c -o siralama -lm
./siralama 10000
```

Parametre en büyük eleman sayısını belirler. Parametre verilmezse 100.000 elemana kadar bütün testler çalışır ve uzun sürer. Windows'ta `siralama.exe 10000` yazın. Program `deney_sonuclari.csv` ve `deney_ortami.txt` dosyalarını yeniden oluşturur.

## Geliştiren

Kerem Aykut
