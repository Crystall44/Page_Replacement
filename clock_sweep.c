#include <stdio.h>
#include <string.h>
#include "clock_sweep.h"

// Инициализация структуры Clock Sweep
// Очищает буфер фреймов, обнуляет биты обращения и устанавливает стрелку часов в начальную позицию (первый фрейм)
void clock_sweep_init(ClockSweep* cs, int frame_count) {
    cs->frame_count = frame_count;
    cs->current_size = 0; // Занятых фреймов пока нет
    cs->clock_hand = 0; // Стрелка указывает на первый фрейм

    for (int i = 0; i < frame_count; i++) {
        cs->frames[i] = -1; // -1 означает пустой фрейм
        cs->reference_bit[i] = false; // Биты обращения сброшены
    }
}

// Обработка одного обращения к странице page
// При попадании устанавливает бит обращения страницы в 1
// При промахе ищет свободный фрейм; если все заняты - крутит стрелку, сбрасывая встреченные единичные биты в 0, пока не найдёт жертву с битом 0
bool clock_sweep_access(ClockSweep* cs, int page) {
    // 1. Проверяем, есть ли страница в буфере (попадание)
    for (int i = 0; i < cs->frame_count; i++) {
        if (cs->frames[i] == page) {
            cs->reference_bit[i] = true; // Отмечаем, что к странице обратились
            return true; // Попадание - вытеснение не нужно
        }
    }

    // 2. Промах - необходимо разместить страницу в буфере

    // 2a. Есть свободный фрейм - просто занимаем его
    if (cs->current_size < cs->frame_count) {
        for (int i = 0; i < cs->frame_count; i++) {
            if (cs->frames[i] == -1) {
                // Нашли пустой фрейм
                cs->frames[i] = page; // Загружаем страницу
                cs->reference_bit[i] = true; // Устанавливаем бит обращения
                cs->current_size++; // Увеличиваем счётчик занятых
                return false; // Был промах
            }
        }
    }

    // 2b. Свободных фреймов нет - крутим стрелку для поиска жертвы
    while (true) {
        if (cs->reference_bit[cs->clock_hand] == false) {
            // Бит = 0: страницу давно не использовали - вытесняем
            cs->frames[cs->clock_hand] = page; // Замещаем страницу
            cs->reference_bit[cs->clock_hand] = true; // Новая страница получает бит = 1

            cs->clock_hand = (cs->clock_hand + 1) % cs->frame_count; // Перевод стрелки на следующий
            return false;
        }
        else {
            // Бит = 1: даём странице второй шанс - сбрасываем бит в 0 и идём дальше
            cs->reference_bit[cs->clock_hand] = false;
            cs->clock_hand = (cs->clock_hand + 1) % cs->frame_count;
        }
    }
}


// Формирует строковое представление текущего состояния буфера
// Формат: [3*' | 1 | 4' | -]  (стрелка на 0)
// Условные обозначения: 
// * - на этот фрейм указывает стрелка часов
// ' - бит обращения установлен (к странице недавно обращались)
// - - фрейм пуст
void clock_sweep_get_state(ClockSweep* cs, char* buffer, int buffer_size) {
    int pos = 0;
    pos += snprintf(buffer + pos, buffer_size - pos, "[");

    for (int i = 0; i < cs->frame_count; i++) {
        if (i > 0) {
            pos += snprintf(buffer + pos, buffer_size - pos, " | ");
        }

        if (cs->frames[i] == -1) {
            pos += snprintf(buffer + pos, buffer_size - pos, "-"); // Пустой фрейм
        }
        else {
            // Номер страницы
            pos += snprintf(buffer + pos, buffer_size - pos, "%d", cs->frames[i]);

            // Если стрелка часов указывает на этот фрейм - помечаем звёздочкой
            if (i == cs->clock_hand) {
                pos += snprintf(buffer + pos, buffer_size - pos, "*");
            }

            // Если бит обращения установлен - помечаем штрихом
            if (cs->reference_bit[i]) {
                pos += snprintf(buffer + pos, buffer_size - pos, "'");
            }
        }
    }

    pos += snprintf(buffer + pos, buffer_size - pos, "]  (стрелка на %d)", cs->clock_hand);
}


// Очистка ресурсов Clock Sweep 
// В данной реализации динамическая память не используется, функция оставлена для единообразия интерфейса с другими алгоритмами
void clock_sweep_destroy(ClockSweep* cs) {
    (void)cs;
}

// Запуск полной симуляции Clock Sweep на заданной строке запросов
SimulationResult clock_sweep_simulate(int page_references[], int reference_count, int frame_count) {
    ClockSweep cs;
    SimulationResult result;

    init_result(&result);
    clock_sweep_init(&cs, frame_count);

    printf("\nСимуляция Clock Sweep (Фреймов: %d)\n", frame_count);
    printf("Обозначения: * = позиция стрелки, ' = бит обращения установлен\n");
    printf("%-8s %-10s %-40s %s\n", "Шаг", "Страница", "Состояние буфера", "Результат");
    printf("----------------------------------------------------------------------\n");

    for (int i = 0; i < reference_count; i++) {
        int page = page_references[i];
        bool hit = clock_sweep_access(&cs, page);

        // Обновляем статистику
        if (hit) {
            result.hits++;
        }
        else {
            result.page_faults++;
        }

        // Выводим текущий шаг в терминал
        char state[256];
        clock_sweep_get_state(&cs, state, sizeof(state));
        printf("%-8d %-10d %-40s %s\n", i + 1, page, state, hit ? "HIT" : "MISS");

        // Сохраняем снимок в лог для последующего анализа
        snprintf(result.steps_log[i], sizeof(result.steps_log[i]), "Шаг %d: Страница %d - %s | %s", i + 1, page, state, hit ? "HIT" : "MISS");
    }

    // Итоговая статистика
    result.total_steps = reference_count;
    result.hit_ratio = (double)result.hits / reference_count * 100.0;

    printf("\nРезультаты Clock Sweep:\n");
    printf("Промахов: %d\n", result.page_faults);
    printf("Попаданий: %d\n", result.hits);
    printf("Процент попаданий: %.1f%%\n", result.hit_ratio);

    clock_sweep_destroy(&cs);
    return result;
}