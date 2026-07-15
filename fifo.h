#ifndef FIFO_H
#define FIFO_H

#include "page_replacement.h"

// Структура FIFO
typedef struct {
	int frames[MAX_FRAMES]; // Массив фреймов
	int frame_count; // Количество фреймов (размер буфера)
	int queue[MAX_FRAMES]; // Очередь для отслеживания порядка
	int queue_front; // Указатель на начало очереди
	int queue_rear; // Указатель на конец очереди
	int queue_size; // Текущий размер очереди
} FIFO;

// Инициализация FIFO с заданным размером буфера
void fifo_init(FIFO* fifo, int frame_count);

// Симуляция FIFO на последовательности обращений
SimulationResult fifo_simulate(int page_references[], int reference_count, int frame_count);

// Обработка одного обращения к странице
bool fifo_access(FIFO* fifo, int page);

// Очистка ресурсов
void fifo_destroy(FIFO* fifo);

// Получить текущее состояние буфера в виде строки
void fifo_get_state(FIFO* fifo, char* buffer, int buffer_size);

SimulationResult fifo_simulate_silent(int page_references[], int reference_count, int frame_count);

#endif
