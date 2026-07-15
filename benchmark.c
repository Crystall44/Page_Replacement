#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include "fifo.h"
#include "lru.h"
#include "clock_sweep.h"

// Таймер
static double get_time_ms(void) {
    LARGE_INTEGER freq, counter;

    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
}

// Генераторы тестовых последовательностей

// 1. Случайный доступ (равномерное распределение)
void generate_random_sequence(int* refs, int count, int max_page) {
    for (int i = 0; i < count; i++) {
        refs[i] = rand() % (max_page + 1);
    }
}

// 2. Локальный доступ (повторяющиеся паттерны)
void generate_local_sequence(int* refs, int count, int max_page) {
    int working_set = max_page / 3;
    for (int i = 0; i < count; i++) {
        if (rand() % 100 < 80) {
            refs[i] = rand() % working_set;
        }
        else {
            refs[i] = working_set + rand() % (max_page - working_set);
        }
    }
}

// Замеры
double bench_fifo(int* refs, int count, int frames) {
    double start = get_time_ms();
    fifo_simulate(refs, count, frames);
    return get_time_ms() - start;
}

double bench_lru(int* refs, int count, int frames) {
    double start = get_time_ms();
    lru_simulate(refs, count, frames);
    return get_time_ms() - start;
}

double bench_clock(int* refs, int count, int frames) {
    double start = get_time_ms();
    clock_sweep_simulate(refs, count, frames);
    return get_time_ms() - start;
}

int fifo_count_faults(int page_references[], int reference_count, int frame_count) {
    FIFO fifo;
    fifo_init(&fifo, frame_count);
    int faults = 0;

    for (int i = 0; i < reference_count; i++) {
        if (!fifo_access(&fifo, page_references[i])) {
            faults++;
        }
    }
    fifo_destroy(&fifo);
    return faults;
}

int lru_count_faults(int page_references[], int reference_count, int frame_count) {
    LRU lru;
    lru_init(&lru, frame_count);
    int faults = 0;

    for (int i = 0; i < reference_count; i++) {
        if (!lru_access(&lru, page_references[i])) {
            faults++;
        }
    }
    lru_destroy(&lru);
    return faults;
}

int clock_count_faults(int page_references[], int reference_count, int frame_count) {
    ClockSweep cs;
    clock_sweep_init(&cs, frame_count);
    int faults = 0;

    for (int i = 0; i < reference_count; i++) {
        if (!clock_sweep_access(&cs, page_references[i])) {
            faults++;
        }
    }
    clock_sweep_destroy(&cs);
    return faults;
}


// Запуск
void run_benchmark(void) {
    printf("\n");
    printf("Сравнение алгоритмов FIFO vs LRU vs CLOCK SWEEP\n");

    srand((unsigned)time(NULL));

    // Параметры тестов
    int seq_lengths[] = { 10000, 50000, 100000, 200000, 500000 };
    int num_lengths = sizeof(seq_lengths) / sizeof(seq_lengths[0]);
    int frame_sizes[] = { 5, 10, 30, 50 };
    int num_frames = sizeof(frame_sizes) / sizeof(frame_sizes[0]);
    int max_page = 500;

    // Для каждого размера кэша
    for (int f = 0; f < num_frames; f++) {
        int frames = frame_sizes[f];
        printf("Размер кэша: %d фреймов\n", frames);

        printf("Тип нагрузки: случайный доступ\n");
        printf("\n| %-10s | %-18s | %-18s | %-18s |\n", "Запросов", "FIFO (мс)", "LRU (мс)", "Clock (мс)");
        printf("|------------|--------------------|--------------------|--------------------|\n");

        for (int t = 0; t < num_lengths; t++) {
            int count = seq_lengths[t];
            int* refs = malloc(count * sizeof(int));
            generate_random_sequence(refs, count, max_page);

            double fifo_time = bench_fifo(refs, count, frames);
            double lru_time = bench_lru(refs, count, frames);
            double clock_time = bench_clock(refs, count, frames);

            // Считаем промахи для каждого алгоритма отдельно
            int fifo_faults = fifo_count_faults(refs, count, frames);
            int lru_faults = lru_count_faults(refs, count, frames);
            int clock_faults = clock_count_faults(refs, count, frames);

            free(refs);

            printf("| %-10d | %-18.2f | %-18.2f | %-18.2f |\n", count, fifo_time, lru_time, clock_time);

            // Константы
            double c_fifo = fifo_time / count;
            double c_lru = lru_time / count;
            double c_clock = clock_time / count;

            printf("|            | Константа: %-7.4f | Константа: %-7.4f | Константа: %-7.4f |\n", c_fifo, c_lru, c_clock);
            printf("|------------|--------------------|--------------------|--------------------|\n");

            // Вывод промахов для каждого алгоритма (только для самого большого набора)
            if (count == seq_lengths[num_lengths - 1]) {
                printf("\nПромахи (для N = %d):\n", count);
                printf("FIFO:  %d\n", fifo_faults);
                printf("LRU:   %d\n", lru_faults);
                printf("Clock: %d\n\n", clock_faults);
            }
        }

        // Локальный доступ
        printf("\n\nТип нагрузки: Локальный доступ (повторяющиеся паттерны)\n");
        printf("\n| %-10s | %-18s | %-18s | %-18s |\n", "Запросов", "FIFO (мс)", "LRU (мс)", "Clock (мс)");
        printf("|------------|--------------------|--------------------|--------------------|\n");

        for (int t = 0; t < num_lengths; t++) {
            int count = seq_lengths[t];
            int* refs = malloc(count * sizeof(int));
            generate_local_sequence(refs, count, max_page);

            double fifo_time = bench_fifo(refs, count, frames);
            double lru_time = bench_lru(refs, count, frames);
            double clock_time = bench_clock(refs, count, frames);

            int fifo_faults = fifo_count_faults(refs, count, frames);
            int lru_faults = lru_count_faults(refs, count, frames);
            int clock_faults = clock_count_faults(refs, count, frames);

            free(refs);

            printf("| %-10d | %-18.2f | %-18.2f | %-18.2f |\n", count, fifo_time, lru_time, clock_time);

            double c_fifo = fifo_time / count;
            double c_lru = lru_time / count;
            double c_clock = clock_time / count;

            printf("|            | Константа: %-7.4f | Константа: %-7.4f | Константа: %-7.4f |\n", c_fifo, c_lru, c_clock);
            printf("|------------|--------------------|--------------------|--------------------|\n");

            // Вывод промахов для каждого алгоритма (только для самого большого набора)
            if (count == seq_lengths[num_lengths - 1]) {
                printf("\nПромахи (для N = %d):\n", count);
                printf("FIFO:  %d\n", fifo_faults);
                printf("LRU:   %d\n", lru_faults);
                printf("Clock: %d\n\n", clock_faults);
            }
        }
    }

    printf("\n\nВыводы:\n");
    printf("Все алгоритмы имеют теоретическую сложность O(1) на операцию\n");
    printf("FIFO - самый быстрый (минимальная константа)\n");
    printf("LRU - самый медленный (максимальная константа, операции со списком)\n");
    printf("Clock Sweep - занимает промежуточное положение\n");
    printf("Разница в константах - это и есть отбрасываемая часть в O-нотации\n");
}