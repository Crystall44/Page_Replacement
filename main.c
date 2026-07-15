#include <stdio.h>
#include <string.h>
#include <locale.h>

#include "page_replacement.h"
#include "fifo.h"
#include "lru.h"
#include "clock_sweep.h"

#include "benchmark.h"

static int passed = 0;
static int failed = 0;

static void check(const char* description, int condition) {
    if (condition) {
        printf("Успешно %s\n", description);
        passed++;
    }
    else {
        printf("Ошибка %s\n", description);
        failed++;
    }
}

// Тест 1: базовые операции - одиночные промахи и попадания
static void test_basic_hits_and_misses(void) {
    printf("\nТест 1: базовые попадания и промахи\n");

    printf("1.1 Первое обращение - всегда промах\n");

    // Строка запросов: каждая страница вызывается дважды подряд
    // Первый вызов - промах (буфер пуст), второй - попадание.
    int refs[] = { 1, 1, 2, 2, 3, 3 };
    int count = 6;
    int frames = 3;

    // FIFO
    SimulationResult r_fifo = fifo_simulate(refs, count, frames);
    check("FIFO: промахов ровно 3 (первое обращение к каждой странице)", r_fifo.page_faults == 3);
    check("FIFO: попаданий ровно 3 (повторные обращения)", r_fifo.hits == 3);

    // LRU
    SimulationResult r_lru = lru_simulate(refs, count, frames);
    check("LRU: промахов ровно 3", r_lru.page_faults == 3);
    check("LRU: попаданий ровно 3", r_lru.hits == 3);

    // Clock Sweep
    SimulationResult r_cs = clock_sweep_simulate(refs, count, frames);
    check("Clock: промахов ровно 3", r_cs.page_faults == 3);
    check("Clock: попаданий ровно 3", r_cs.hits == 3);

    printf("\n1.2 Все три алгоритма на одном буфере — результат совпадает\n");
    check("FIFO == LRU по промахам", r_fifo.page_faults == r_lru.page_faults);
    check("LRU == Clock по промахам", r_lru.page_faults == r_cs.page_faults);
}

// Тест 2: аномалия Белади для FIFO
static void test_belady_anomaly(void) {
    printf("\n\nТест 2: аномалия Белади (FIFO)\n");

    printf("Классический пример, где увеличение числа фреймов приводит к росту промахов для FIFO.\n\n");

    // Строка запросов: 1 2 3 4 1 2 5 1 2 3 4 5
    // При 3 фреймах: 9 промахов
    // При 4 фреймах: 10 промахов
    int refs[] = { 1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5 };
    int count = 12;

    printf("Строка запросов: 1 2 3 4 1 2 5 1 2 3 4 5\n\n");

    // 3 фрейма
    SimulationResult fifo_3 = fifo_simulate(refs, count, 3);
    SimulationResult lru_3 = lru_simulate(refs, count, 3);
    SimulationResult cs_3 = clock_sweep_simulate(refs, count, 3);

    // 4 фрейма
    SimulationResult fifo_4 = fifo_simulate(refs, count, 4);
    SimulationResult lru_4 = lru_simulate(refs, count, 4);
    SimulationResult cs_4 = clock_sweep_simulate(refs, count, 4);

    printf("\nСравнение промахов (3 фрейма - 4 фрейма):\n");
    printf("FIFO: %d - %d\n", fifo_3.page_faults, fifo_4.page_faults);
    printf("LRU: %d - %d\n", lru_3.page_faults, lru_4.page_faults);
    printf("Clock Sweep: %d - %d\n", cs_3.page_faults, cs_4.page_faults);

    printf("\nОжидаемое поведение:\n");
    printf("FIFO: промахов стало больше при большем буфере - аномалия Белади\n");
    printf("LRU и Clock: промахов стало меньше или столько же\n");

    check("FIFO: аномалия Белади (4 фрейма >= 3 фрейма по промахам)", fifo_4.page_faults >= fifo_3.page_faults);
    check("LRU: нет аномалии (4 фрейма <= 3 фрейма по промахам)", lru_4.page_faults <= lru_3.page_faults);
}


// Тест 3: Clock Sweep - демонстрация второго шанса
static void test_clock_sweep_second_chance(void) {
    printf("\n\nТест 3: Clock Sweep — механика второго шанса\n");

    printf("Демонстрация того, как бит обращения защищает недавно использованные страницы от вытеснения.\n\n");

    // Сценарий: Буфер из 3 фреймов
    // 1. Загружаем 1, 2, 3 - все получают бит = 1.
    // 2. Обращаемся к 1 и 2 ещё раз - биты остаются 1.
    // 3. Добавляем 4 - стрелка ищет жертву с битом 0.
    // Страницы 1 и 2 со вторым шансом защищены, вытесняется 3.
    int refs[] = { 1, 2, 3, 1, 2, 4 };
    int count = 6;
    int frames = 3;

    SimulationResult cs = clock_sweep_simulate(refs, count, frames);

    printf("\nОжидание: страницы 1 и 2 защищены битами обращения, вытеснена страница 3 (к ней не обращались повторно)\n");

    check("Clock Sweep: всего промахов при таком сценарии - 4", cs.page_faults == 4);
    check("Clock Sweep: попаданий - 2 (повторные обращения к 1 и 2)", cs.hits == 2);
}


// Тест 4: LRU против FIFO - ценность истории обращений
static void test_lru_vs_fifo(void) {
    printf("\n\nТест 4: LRU против FIFO - учёт истории обращений\n");

    printf("Сценарий: циклический доступ к большему числу страниц, чем размер буфера. LRU должен показать лучший результат.\n\n");

    // Буфер из 3 фреймов
    // Страницы 1 и 2 - частые (рабочий набор), страницы 3 и 4 - эпизодические
    // LRU должен сохранить 1 и 2 лучше, чем FIFO
    int refs[] = { 1, 2, 3, 1, 2, 4, 1, 2, 5, 1, 2 };
    int count = 11;
    int frames = 3;

    SimulationResult r_fifo = fifo_simulate(refs, count, frames);
    SimulationResult r_lru = lru_simulate(refs, count, frames);
    SimulationResult r_cs = clock_sweep_simulate(refs, count, frames);

    printf("\nСравнение процента попаданий:\n");
    printf("FIFO: %.1f%%\n", r_fifo.hit_ratio);
    printf("LRU: %.1f%%\n", r_lru.hit_ratio);
    printf("Clock Sweep: %.1f%%\n", r_cs.hit_ratio);

    check("LRU лучше FIFO (больше попаданий)", r_lru.hits > r_fifo.hits);
    check("LRU: попаданий больше 0 (сохраняет частые страницы)", r_lru.hits > 0);
    check("Clock Sweep: попаданий больше 0 (аналогично LRU)", r_cs.hits > 0);
}

// Тест 5: реальные сценарии
static void test_real_scenarios(void) {
    printf("\n\nТест 5: реальные сценарии использования\n");

    // 5.1 Кэш страниц базы данных
    printf("5.1 Буферный кэш СУБД (страницы таблиц и индексов)\n");
    printf("Сценарий: страницы индекса (1,2) запрашиваются очень часто, страницы данных (3,4,5) - эпизодически. Буфер: 3 фрейма.\n");

    // Частые страницы 1,2 (по 7 обращений), редкие 3,4,5 (по 2)
    int db_refs[] = { 1, 2, 3, 1, 2, 4, 1, 2, 5, 1, 2, 3, 1, 2, 4, 1, 2, 5, 1, 2 };
    int db_count = sizeof(db_refs) / sizeof(db_refs[0]);

    printf("FIFO:\n");
    SimulationResult db_fifo = fifo_simulate(db_refs, db_count, 3);
    printf("\nLRU:\n");
    SimulationResult db_lru = lru_simulate(db_refs, db_count, 3);
    printf("\nClock Sweep:\n");
    SimulationResult db_cs = clock_sweep_simulate(db_refs, db_count, 3);

    printf("\nВывод: LRU сохраняет частые страницы индекса в буфере,\n"
        "FIFO теряет их при каждом приходе редкой страницы данных.\n"
        "Clock Sweep в данном сценарии ведёт себя как FIFO.\n");

    check("СУБД: LRU лучше FIFO", db_lru.hit_ratio > db_fifo.hit_ratio);
    check("СУБД: Clock Sweep не хуже FIFO", db_cs.hit_ratio >= db_fifo.hit_ratio);
    check("СУБД: LRU лучше Clock Sweep", db_lru.hit_ratio > db_cs.hit_ratio);

    // 5.2 Кэш файловой системы (страничный кэш в ОС)
    printf("\n5.2 Страничный кэш файловой системы\n");
    printf("Сценарий: страницы кода библиотеки (10,11) активно используются, перемежаясь с последовательным чтением данных (20-23)\n");
    printf("Размер буфера: 3 фрейма.\n\n");

    // Код библиотеки (10,11) – рабочий набор, к которому постоянно обращаются.
    // Чтение данных (20..23) – эпизодические страницы, после каждой снова происходит обращение к коду
    int fs_refs[] = {10, 11, 20, 10, 11, 21, 10, 11, 22, 10, 11, 23, 10, 11, 20, 10, 11};
    int fs_count = sizeof(fs_refs) / sizeof(fs_refs[0]);

    printf("LRU:\n");
    SimulationResult fs_lru = lru_simulate(fs_refs, fs_count, 3);

    printf("\nFIFO:\n");
    SimulationResult fs_fifo = fifo_simulate(fs_refs, fs_count, 3);

    printf("\nВывод: LRU сохраняет страницы кода в буфере между обращениями, FIFO вытесняет их при каждой новой странице данных.\n");

    check("ФС: LRU лучше FIFO на смешанной нагрузке", fs_lru.hit_ratio > fs_fifo.hit_ratio);

    // 5.3 Загрязнение кэша (Cache Pollution)
    printf("\n5.3 Защита от загрязнения кэша\n");
    printf("Сценарий: приложение активно работает с 3 страницами (1,2,3), затем проходит длинная волна однократных запросов (10-17), и снова возврат к рабочим страницам\n");
    printf("Размер буфера: 5 фреймов.\n\n");

    int poll_refs[100];
    int poll_count = 0;

    // Фаза 1: рабочие страницы (1,2,3) – много обращений
    for (int i = 0; i < 6; i++) {
        poll_refs[poll_count++] = 1;
        poll_refs[poll_count++] = 2;
        poll_refs[poll_count++] = 3;
    }

    // Фаза 2: волна одноразовых страниц (10..17)
    for (int i = 10; i < 18; i++) {
        poll_refs[poll_count++] = i;
    }

    // Фаза 3: возврат к рабочим страницам
    for (int i = 0; i < 3; i++) {
        poll_refs[poll_count++] = 1;
        poll_refs[poll_count++] = 2;
        poll_refs[poll_count++] = 3;
    }

    printf("LRU:\n");
    SimulationResult poll_lru = lru_simulate(poll_refs, poll_count, 5);
    printf("\nFIFO:\n");
    SimulationResult poll_fifo = fifo_simulate(poll_refs, poll_count, 5);
    printf("\nClock Sweep:\n");
    SimulationResult poll_cs = clock_sweep_simulate(poll_refs, poll_count, 5);

    printf("\nВывод: при чисто последовательном сканировании без повторных обращений \nк рабочим страницам все три алгоритма одинаково теряют рабочий набор\n" 
        "В реальных СУБД применяются модифицированные алгоритмы (clock‑sweep с учетом usage count),\n чтобы минимизировать такой эффект.\n");


    check("Загрязнение: LRU не хуже FIFO", poll_lru.hit_ratio >= poll_fifo.hit_ratio);
    check("Загрязнение: Clock Sweep не хуже FIFO", poll_cs.hit_ratio >= poll_fifo.hit_ratio);
}

// Тест 6: сравнение всех трёх алгоритмов на разных нагрузках
static void test_comprehensive_comparison(void) {
    printf("\n\nТест 6: сводное сравнение алгоритмов\n");

    // Три типа нагрузки:
    // А. Частые обращения к малому набору страниц
    // Б. Случайные обращения с повторами
    // В. Последовательное сканирование с периодическим возвратом к началу 

    int frames = 3;

    // Нагрузка А: частые 1,2 и редкие 3,4,5
    printf("Нагрузка А: частые 1,2 и редкие 3,4,5 (буфер 3)\n");
    int pattern_a[] = { 1,2,3,4,2,1,5,2,1,3,2,1,4,2,1,5 };
    int count_a = sizeof(pattern_a) / sizeof(pattern_a[0]);

    SimulationResult a_fifo = fifo_simulate(pattern_a, count_a, 3);
    SimulationResult a_lru = lru_simulate(pattern_a, count_a, 3);
    SimulationResult a_cs = clock_sweep_simulate(pattern_a, count_a, 3);

    printf("\nПопадания (Нагрузка А):\n");
    printf("FIFO: %d/%d (%.1f%%)\n", a_fifo.hits, count_a, a_fifo.hit_ratio);
    printf("LRU: %d/%d (%.1f%%)\n", a_lru.hits, count_a, a_lru.hit_ratio);
    printf("Clock Sweep: %d/%d (%.1f%%)\n", a_cs.hits, count_a, a_cs.hit_ratio);

    // Нагрузка Б: случайный доступ
    printf("\nНагрузка Б: случайные обращения к 8 страницам с повторами\n");
    int pattern_b[] = {3, 3, 7, 1, 8, 8, 4, 6, 6, 2, 5, 8, 1, 1, 7, 3, 3, 6, 2, 4};

    SimulationResult b_fifo = fifo_simulate(pattern_b, 20, frames);
    SimulationResult b_lru = lru_simulate(pattern_b, 20, frames);
    SimulationResult b_cs = clock_sweep_simulate(pattern_b, 20, frames);

    printf("\nПопадания (Нагрузка Б):\n");
    printf("FIFO: %d/20 (%.1f%%)\n", b_fifo.hits, b_fifo.hit_ratio);
    printf("LRU: %d/20 (%.1f%%)\n", b_lru.hits, b_lru.hit_ratio);
    printf("Clock Sweep: %d/20 (%.1f%%)\n", b_cs.hits, b_cs.hit_ratio);

    // Нагрузка В: последовательное сканирование
    printf("\nНагрузка В: последовательное сканирование 1..4 (буфер 4)\n");
    int pattern_c[] = { 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4 };

    int frames_v = 4; // для последовательного сканирования нужно больше фреймов

    SimulationResult c_fifo = fifo_simulate(pattern_c, 20, frames_v);
    SimulationResult c_lru = lru_simulate(pattern_c, 20, frames_v);
    SimulationResult c_cs = clock_sweep_simulate(pattern_c, 20, frames_v);

    printf("\nПопадания (Нагрузка В):\n");
    printf("FIFO: %d/20 (%.1f%%)\n", c_fifo.hits, c_fifo.hit_ratio);
    printf("LRU: %d/20 (%.1f%%)\n", c_lru.hits, c_lru.hit_ratio);
    printf("Clock Sweep: %d/20 (%.1f%%)\n", c_cs.hits, c_cs.hit_ratio);

    // Итоговые проверки
    printf("\nИтоговые замечания:\n");
    printf("LRU и Clock Sweep близки и оба лучше FIFO на повторяющихся паттернах\n");
    printf("На случайном доступе с повторами все алгоритмы работоспособны\n");
    printf("На последовательном сканировании все алгоритмы корректны\n");

    check("Нагрузка А: LRU лучше FIFO", a_lru.hits > a_fifo.hits);
    check("Нагрузка А: Clock Sweep не хуже FIFO", a_cs.hits >= a_fifo.hits);
    check("Нагрузка Б: все алгоритмы дают ненулевые попадания", b_fifo.hits > 0 && b_lru.hits > 0 && b_cs.hits > 0);
    check("Нагрузка В: все алгоритмы дают попадания", c_fifo.hits > 0 && c_lru.hits > 0 && c_cs.hits > 0);
}


int main(void) {
    setlocale(LC_ALL, "Russian");

    printf("Тесты алгоритмов замещения страниц FIFO, LRU, Clock Sweep\n");

    test_basic_hits_and_misses();
    test_belady_anomaly();
    test_clock_sweep_second_chance();
    test_lru_vs_fifo();
    test_real_scenarios();
    test_comprehensive_comparison();

    printf("Итоги:\n");
    printf("Пройдено проверок: %d\n", passed);
    printf("Провалено: %d\n", failed);
    printf("Всего: %d\n", passed + failed);

    if (failed == 0) {
        printf("\nВсе тесты пройдены успешно!\n");
    }
    else {
        printf("\nВнимание: есть проваленные проверки.\n");
    }

    run_benchmark();

    return 0;
}