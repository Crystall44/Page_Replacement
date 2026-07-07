#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lru.h"

// Инициализация структуры LRU
// Создаёт пустой двусвязный список и обнуляет хеш-таблицу для быстрого поиска страниц в буфере
void lru_init(LRU* lru, int frame_count) {
    lru->frame_count = frame_count;
    lru->current_size = 0;

    lru->head = NULL; // Голова списка - самая недавно использованная страница 
    lru->tail = NULL; // Хвост списка - самая давно не использованная (LRU)

    // Инициализация хеш-таблицы: все указатели NULL
    for (int i = 0; i <= MAX_PAGE_NUMBER; i++) {
        lru->hash_map[i] = NULL;
    }
}

// Создаёт новый узел двусвязного списка для страницы page
LRUNode* lru_create_node(int page) {
    LRUNode* node = (LRUNode*)malloc(sizeof(LRUNode));

    if (node) {
        node->page = page;
        node->prev = NULL;
        node->next = NULL;
    }

    return node;
}

// Перемещает существующий узел в начало списка
// Используется при повторном обращении к странице, уже находящейся в буфере
void lru_move_to_front(LRU* lru, LRUNode* node) {
    // Если узел уже в начале - ничего не делаем
    if (lru->head == node) {
        return;
    }

    // Вынимаем узел из текущей позиции в списке
    if (node->prev) {
        node->prev->next = node->next;
    }

    if (node->next) {
        node->next->prev = node->prev;
    }

    // Если это был хвост, обновляем - хвостом становится предыдущий
    if (lru->tail == node) {
        lru->tail = node->prev;
    }

    // Вставляем узел в начало списка
    node->next = lru->head;
    node->prev = NULL;

    if (lru->head) {
        lru->head->prev = node;
    }
    lru->head = node;

    // Если список был пуст, новый узел - одновременно и голова, и хвост
    if (lru->tail == NULL) {
        lru->tail = node;
    }
}

// Удаляет хвост списка - страницу, к которой дольше всего не обращались
void lru_remove_tail(LRU* lru) {
    if (lru->tail == NULL) {
        return; // Список пуст
    }

    LRUNode* old_tail = lru->tail;

    // Удаляем страницу из хеш-таблицы
    if (old_tail->page >= 0 && old_tail->page <= MAX_PAGE_NUMBER) {
        lru->hash_map[old_tail->page] = NULL;
    }

    // Смещаем хвост на предыдущий узел
    lru->tail = old_tail->prev;

    if (lru->tail) {
        lru->tail->next = NULL;
    }
    else {
        // Список стал полностью пустым
        lru->head = NULL;
    }

    free(old_tail);
    lru->current_size--;
}

// Обработка одного обращения к странице page
// При попадании страница перемещается в начало списка
// При промахе добавляется в начало, а если буфер полон вытесняется хвост
bool lru_access(LRU* lru, int page) {
    // 1. Проверяем, есть ли страница в буфере
    if (page >= 0 && page <= MAX_PAGE_NUMBER && lru->hash_map[page] != NULL) {
        // Попадание - страница становится самой недавно использованной
        lru_move_to_front(lru, lru->hash_map[page]);
        return true;
    }

    // 2. Промах - необходимо разместить страницу в буфере

    // 2a. Есть свободный фрейм - просто добавляем страницу в начало списка
    if (lru->current_size < lru->frame_count) {
        LRUNode* new_node = lru_create_node(page);

        if (new_node == NULL) {
            return false;
        }

        // Вставляем в начало двусвязного списка
        new_node->next = lru->head;

        if (lru->head) {
            lru->head->prev = new_node;
        }

        lru->head = new_node;

        // Если список был пуст - новый узел также становится хвостом
        if (lru->tail == NULL) {
            lru->tail = new_node;
        }

        // Регистрируем страницу в хеш-таблице
        lru->hash_map[page] = new_node;
        lru->current_size++;
    }
    // 2b. Свободных фреймов нет - вытесняем хвост
    else {
        lru_remove_tail(lru); // Удаляем страницу, к которой дольше всего не обращались

        // Добавляем новую страницу в начало
        LRUNode* new_node = lru_create_node(page);

        if (new_node == NULL) {
            return false;
        }

        new_node->next = lru->head;

        if (lru->head) {
            lru->head->prev = new_node;
        }

        lru->head = new_node;

        if (lru->tail == NULL) {
            lru->tail = new_node;
        }

        lru->hash_map[page] = new_node;
        lru->current_size++;
    }

    return false;
}


// Формирует строковое представление текущего состояния буфера
// Формат: [3 | 1 | 4 | -]  (от недавних к старым)
// Страницы выводятся в порядке от головы к хвосту
void lru_get_state(LRU* lru, char* buffer, int buffer_size) {
    int pos = 0;
    pos += snprintf(buffer + pos, buffer_size - pos, "[");

    // Инициализируем массив пустыми значениями
    int pages[MAX_FRAMES];
    for (int i = 0; i < MAX_FRAMES; i++) {
        pages[i] = -1;
    }

    // Собираем страницы от головы к хвосту
    int count = 0;
    LRUNode* current = lru->head;

    while (current != NULL && count < lru->frame_count) {
        pages[count++] = current->page;
        current = current->next;
    }

    for (int i = 0; i < lru->frame_count; i++) {
        if (i > 0) {
            pos += snprintf(buffer + pos, buffer_size - pos, " | ");
        }

        if (pages[i] == -1) {
            pos += snprintf(buffer + pos, buffer_size - pos, "-");
        }
        else {
            pos += snprintf(buffer + pos, buffer_size - pos, "%d", pages[i]);
        }
    }

    pos += snprintf(buffer + pos, buffer_size - pos, "]  (от недавних к старым)");
}


// Очистка всех ресурсов LRU 
// Освобождает память, занятую узлами двусвязного списка, и обнуляет все указатели хеш-таблицы
void lru_destroy(LRU* lru) {
    // Проходим по всему списку и освобождаем каждый узел
    LRUNode* current = lru->head;

    while (current != NULL) {
        LRUNode* next = current->next;
        free(current);
        current = next;
    }

    // Обнуляем структурные поля
    lru->head = NULL;
    lru->tail = NULL;
    lru->current_size = 0;

    // Очищаем хеш-таблицу
    for (int i = 0; i <= MAX_PAGE_NUMBER; i++) {
        lru->hash_map[i] = NULL;
    }
}


// Запуск полной симуляции LRU на заданной строке запросов
SimulationResult lru_simulate(int page_references[], int reference_count, int frame_count) {
    LRU lru;
    SimulationResult result;

    init_result(&result);
    lru_init(&lru, frame_count);

    printf("\nСимуляция LRU (Фреймов: %d)\n", frame_count);
    printf("%-8s %-10s %-35s %s\n", "Шаг", "Страница", "Состояние буфера", "Результат");
    printf("-------------------------------------------------------------------\n");

    for (int i = 0; i < reference_count; i++) {
        int page = page_references[i];
        bool hit = lru_access(&lru, page);

        // Обновляем статистику
        if (hit) {
            result.hits++;
        }
        else {
            result.page_faults++;
        }

        // Выводим текущий шаг в терминал
        char state[256];
        lru_get_state(&lru, state, sizeof(state));
        printf("%-8d %-10d %-35s %s\n", i + 1, page, state, hit ? "HIT" : "MISS");

        // Сохраняем снимок в лог для последующего анализа
        snprintf(result.steps_log[i], sizeof(result.steps_log[i]), "Шаг %d: Страница %d - %s | %s", i + 1, page, state, hit ? "HIT" : "MISS");
    }

    // Итоговая статистика
    result.total_steps = reference_count;
    result.hit_ratio = (double)result.hits / reference_count * 100.0;

    printf("\nРезультаты LRU:\n");
    printf("Промахов: %d\n", result.page_faults);
    printf("Попаданий: %d\n", result.hits);
    printf("Процент попаданий: %.1f%%\n", result.hit_ratio);

    lru_destroy(&lru);
    return result;
}