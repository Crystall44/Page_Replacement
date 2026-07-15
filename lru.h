#ifndef LRU_H
#define LRU_H

#include "page_replacement.h"

// Узел для двусвязного списка и хеш-таблицы
typedef struct LRUNode {
    int page;
    struct LRUNode* prev;
    struct LRUNode* next;
} LRUNode;

// Структура LRU
typedef struct {
    int frame_count; // Количество фреймов
    int current_size; // Текущее количество страниц в памяти
    LRUNode* head; // Голова списка (самая недавняя)
    LRUNode* tail; // Хвост списка (самая старая)
    LRUNode* hash_map[MAX_PAGE_NUMBER + 1]; // Хеш-таблица для быстрого поиска
} LRU;

// Инициализация LRU с заданным размером буфера
void lru_init(LRU* lru, int frame_count);

// Симуляция LRU на последовательности обращений
SimulationResult lru_simulate(int page_references[], int reference_count, int frame_count);

// Обработка одного обращения к странице
bool lru_access(LRU* lru, int page);

// Очистка ресурсов
void lru_destroy(LRU* lru);

// Получить текущее состояние буфера в виде строки
void lru_get_state(LRU* lru, char* buffer, int buffer_size);

// Вспомогательные функции для работы со списком
LRUNode* lru_create_node(int page);
void lru_move_to_front(LRU* lru, LRUNode* node);
void lru_remove_tail(LRU* lru);

SimulationResult lru_simulate_silent(int page_references[], int reference_count, int frame_count);

#endif
