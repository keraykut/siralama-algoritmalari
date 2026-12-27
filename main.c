#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

// Sabit tohum: deneyler aynı verilerle tekrarlanabilsin diye
#define SEED 2026

// Performans metriklerini tutacağımız yapı
typedef struct {
    long long comparisons;
    long long moves;    // Dizi elemanı atama sayısı (1 swap = 3 atama)
    int depth;          // Anlık recursion derinliği
    int max_depth;      // Ulaşılan en büyük recursion derinliği
} Metrics;

// Yüksek hassasiyetli zamanlayıcı (saniye cinsinden)
double now_sec(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
#endif
}

// 30 Bitlik Sayı Elde Et
int rand30(void) {
    return ((rand() & 0x7FFF) << 15) | (rand() & 0x7FFF);
}

void enter_rec(Metrics *m) {
    m->depth++;
    if (m->depth > m->max_depth) m->max_depth = m->depth;
}

void exit_rec(Metrics *m) {
    m->depth--;
}

// 1. VERİ ÜRETİM FONKSİYONLARI

bool is_sorted(int arr[], int n) {
    for (int i = 0; i < n - 1; i++) {
        if (arr[i] > arr[i + 1]) return false;
    }
    return true;
}

void generate_random(int arr[], int n) {
    for (int i = 0; i < n; i++) arr[i] = rand30() % n + 1;
}

void generate_sorted(int arr[], int n) {
    for (int i = 0; i < n; i++) arr[i] = i + 1;
}

void generate_reverse(int arr[], int n) {
    for (int i = 0; i < n; i++) arr[i] = n - i;
}

// n*%5 kadar rastgele swap -> elemanların yaklaşık %10'u yerinden oynar
void generate_nearly_sorted(int arr[], int n) {
    generate_sorted(arr, n);
    int swap_count = (n * 10) / 100 / 2;
    for (int k = 0; k < swap_count; k++) {
        int i = rand30() % n;
        int j = rand30() % n;
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

// 2. SIRALAMA ALGORİTMALARI


void bubblesort(int dizi[], int n, Metrics *m) {
    for (int i = 0; i < n - 1; i++) {
        int flag = 0;
        for (int j = 0; j < n - i - 1; j++) {
            m->comparisons++;
            if (dizi[j] > dizi[j + 1]) {
                int temp = dizi[j];
                dizi[j] = dizi[j + 1];
                dizi[j + 1] = temp;
                flag = 1;
                m->moves += 3;
            }
        }
        if (flag == 0) break;
    }
}

void selectionSort(int dizi[], int n, Metrics *m) {
    int min;
    for (int i = 0; i < n - 1; i++) {
        min = i;
        for (int j = i + 1; j < n; j++) {
            m->comparisons++;
            if (dizi[min] > dizi[j]) {
                min = j;
            }
        }
        if (min != i) {
            int temp = dizi[i];
            dizi[i] = dizi[min];
            dizi[min] = temp;
            m->moves += 3;
        }
    }
}

void insertionSort(int dizi[], int n, Metrics *m) {
    int j, key;
    for (int i = 1; i < n; i++) {
        key = dizi[i];
        j = i - 1;
        m->moves++;

        while (j >= 0) {
            m->comparisons++;
            if (dizi[j] > key) {
                dizi[j + 1] = dizi[j];
                m->moves++;
                j--;
            } else {
                break;
            }
        }
        dizi[j + 1] = key;
        m->moves++;
    }
}

// Gap dizisi: n/2, n/4, ..., 1 (Shell'in orijinal dizisi)
void shellSort(int dizi[], int n, Metrics *m) {
    int j, key;
    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; i++) {
            key = dizi[i];
            j = i - gap;
            m->moves++;

            while (j >= 0) {
                m->comparisons++;
                if (dizi[j] > key) {
                    dizi[j + gap] = dizi[j];
                    m->moves++;
                    j -= gap;
                } else {
                    break;
                }
            }
            dizi[j + gap] = key;
            m->moves++;
        }
    }
}

int partition(int dizi[], int low, int high, Metrics *m) {

    int mid = low + (high - low) / 2;
    int t_mid = dizi[mid];
    dizi[mid] = dizi[high];
    dizi[high] = t_mid;
    m->moves += 3;

    int pivot = dizi[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        m->comparisons++;
        if (dizi[j] <= pivot) {
            i++;
            int temp = dizi[i];
            dizi[i] = dizi[j];
            dizi[j] = temp;
            m->moves += 3;
        }
    }
    int temp = dizi[i + 1];
    dizi[i + 1] = dizi[high];
    dizi[high] = temp;
    m->moves += 3;

    return (i + 1);
}

void quickSort(int dizi[], int low, int high, Metrics *m) {
    enter_rec(m);
    if (low < high) {
        int pivot = partition(dizi, low, high, m);
        quickSort(dizi, low, pivot - 1, m);
        quickSort(dizi, pivot + 1, high, m);
    }
    exit_rec(m);
}

void merge(int dizi[], int low, int mid, int high, Metrics *m, int temp[]) {
    int i = low;
    int j = mid + 1;
    int k = low;

    while (i <= mid && j <= high) {
        m->comparisons++;
        if (dizi[i] <= dizi[j]) {
            temp[k] = dizi[i];
            i++; k++;
        } else {
            temp[k] = dizi[j];
            j++; k++;
        }
        m->moves++;
    }
    while (j <= high) {
        temp[k] = dizi[j];
        j++; k++;
        m->moves++;
    }
    while (i <= mid) {
        temp[k] = dizi[i];
        i++; k++;
        m->moves++;
    }
    for (int idx = low; idx <= high; idx++) {
        dizi[idx] = temp[idx];
        m->moves++;
    }
}

void mergeSort(int dizi[], int low, int high, Metrics *m, int temp[]) {
    enter_rec(m);
    if (low < high) {
        int mid = (low + high) / 2;
        mergeSort(dizi, low, mid, m, temp);
        mergeSort(dizi, mid + 1, high, m, temp);
        merge(dizi, low, mid, high, m, temp);
    }
    exit_rec(m);
}

void heapify(int arr[], int n, int i, Metrics *m) {
    enter_rec(m);
    int largest = i;
    int l = 2 * i + 1;
    int r = 2 * i + 2;

    if (l < n) {
        m->comparisons++;
        if (arr[l] > arr[largest]) largest = l;
    }
    if (r < n) {
        m->comparisons++;
        if (arr[r] > arr[largest]) largest = r;
    }
    if (largest != i) {
        int temp = arr[i];
        arr[i] = arr[largest];
        arr[largest] = temp;
        m->moves += 3;
        heapify(arr, n, largest, m);
    }
    exit_rec(m);
}

void heapSort(int arr[], int n, Metrics *m) {
    for (int i = n / 2 - 1; i >= 0; i--) {
        heapify(arr, n, i, m);
    }
    for (int i = n - 1; i > 0; i--) {
        int temp = arr[0];
        arr[0] = arr[i];
        arr[i] = temp;
        m->moves += 3;
        heapify(arr, i, 0, m);
    }
}

// Tüm algoritmaları aynı imzayla çağırabilmek için sarmalayıcılar
int *merge_temp = NULL; // Merge Sort yardımcı dizisi (en büyük n için bir kez ayrılır)

void quickSortWrap(int dizi[], int n, Metrics *m) { quickSort(dizi, 0, n - 1, m); }
void mergeSortWrap(int dizi[], int n, Metrics *m) { mergeSort(dizi, 0, n - 1, m, merge_temp); }

typedef void (*SortFunc)(int[], int, Metrics *);

// 3. TEST ALTYAPISI

void write_environment(void) {
    FILE *env = fopen("deney_ortami.txt", "w");
    if (!env) return;
#if defined(__clang__)
    fprintf(env, "Derleyici: Clang %s\n", __clang_version__);
#elif defined(__GNUC__)
    fprintf(env, "Derleyici: GCC %s\n", __VERSION__);
#elif defined(_MSC_VER)
    fprintf(env, "Derleyici: MSVC %d\n", _MSC_VER);
#endif
#ifdef __MINGW64_VERSION_STR
    fprintf(env, "MinGW-w64: %s\n", __MINGW64_VERSION_STR);
#endif
#ifdef __OPTIMIZE__
    fprintf(env, "Optimizasyon: acik (Release)\n");
#else
    fprintf(env, "Optimizasyon: kapali (Debug, -O0)\n");
#endif
#ifdef _WIN32
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    fprintf(env, "Zamanlayici: QueryPerformanceCounter, frekans %lld Hz\n", (long long)freq.QuadPart);
#else
    fprintf(env, "Zamanlayici: clock_gettime(CLOCK_MONOTONIC)\n");
#endif
    fprintf(env, "Tohum (seed): %d\n", SEED);
    fclose(env);
}

int main(int argc, char *argv[]) {
    srand(SEED);

    int max_n = (argc > 1) ? atoi(argv[1]) : 0;

    FILE *file = fopen("deney_sonuclari.csv", "w");
    if (!file) {
        printf("Dosya olusturulamadi!\n");
        return 1;
    }
    write_environment();

    fprintf(file, "Algoritma;Veri Tipi;n;Ortalama Sure(sn);Std Sapma(sn);Karsilastirma;Hareket(Atama);Max Rekursiyon Derinligi\n");

    int sizes[] = {100, 1000, 5000, 10000, 50000, 100000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    int num_runs = 5; // Ortalamayı almak için her testi 5 kez yapacağız

    char *dist_names[] = {"Random", "Sorted", "Reverse", "Nearly_Sorted"};
    void (*dist_funcs[])(int [], int) = {generate_random, generate_sorted, generate_reverse, generate_nearly_sorted};
    int num_dists = 4;

    char *algo_names[] = {"Selection", "Insertion", "Bubble", "Shell", "Quick", "Merge", "Heap"};
    SortFunc algo_funcs[] = {selectionSort, insertionSort, bubblesort, shellSort, quickSortWrap, mergeSortWrap, heapSort};
    int num_algos = 7;

    int biggest = sizes[num_sizes - 1];
    merge_temp = (int *)malloc(biggest * sizeof(int));
    int *test_arr = (int *)malloc(biggest * sizeof(int));

    printf("Deneyler basladi. Bu islem veri boyutuna gore biraz zaman alabilir...\n\n");
    double total_start = now_sec();

    for (int s = 0; s < num_sizes; s++) {
        int n = sizes[s];
        if (max_n > 0 && n > max_n) continue;

        for (int d = 0; d < num_dists; d++) {

            int *base_arr = (int *)malloc(n * sizeof(int));
            dist_funcs[d](base_arr, n);

            for (int a = 0; a < num_algos; a++) {
                Metrics m;

                // Isınma çalıştırması: önbellek/başlangıç maliyetleri ölçüme karışmasın diye sonucu kaydedilmez
                memcpy(test_arr, base_arr, n * sizeof(int));
                memset(&m, 0, sizeof(m));
                algo_funcs[a](test_arr, n, &m);

                double total_time = 0, total_sq = 0;
                long long total_comp = 0, total_moves = 0;
                int max_depth = 0;

                for (int r = 0; r < num_runs; r++) {
                    // Her çalıştırma aynı başlangıç dizisinin kopyası üzerinde yapılır
                    memcpy(test_arr, base_arr, n * sizeof(int));
                    memset(&m, 0, sizeof(m));

                    double start = now_sec();
                    algo_funcs[a](test_arr, n, &m);
                    double end = now_sec();

                    // Doğruluk kontrolü (süre ölçümünün dışında)
                    if (!is_sorted(test_arr, n)) {
                        printf("HATA: %s - %s (n=%d) dogru siralamadi!\n", algo_names[a], dist_names[d], n);
                        return 1;
                    }

                    double t = end - start;
                    total_time += t;
                    total_sq += t * t;
                    total_comp += m.comparisons;
                    total_moves += m.moves;
                    if (m.max_depth > max_depth) max_depth = m.max_depth;
                }

                double mean = total_time / num_runs;
                double var = total_sq / num_runs - mean * mean;
                double std = var > 0 ? sqrt(var) : 0;

                fprintf(file, "%s;%s;%d;%.9f;%.9f;%lld;%lld;%d\n", algo_names[a], dist_names[d], n,
                        mean, std, total_comp / num_runs, total_moves / num_runs, max_depth);
                fflush(file);
                printf("%-9s - %-13s (n=%6d) tamamlandi: %.6f sn\n", algo_names[a], dist_names[d], n, mean);
            }

            free(base_arr);
        }
    }

    free(test_arr);
    free(merge_temp);
    fclose(file);
    printf("\nTum deneyler basariyla tamamlandi (%.1f sn). Sonuclar 'deney_sonuclari.csv' dosyasina kaydedildi.\n",
           now_sec() - total_start);
    return 0;
}
