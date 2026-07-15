#ifndef CLOCK_SWEEP_H
#define CLOCK_SWEEP_H

#include "page_replacement.h"
#include <stdbool.h>

// Структура Clock Sweep
typedef struct {
	int frames[MAX_FRAMES]; // Массив фреймов
	bool reference_bit[MAX_FRAMES]; // Бит обращения для каждого фрейма
	int frame_count; // Количество фреймов
	int current_size; // Текущее количество страниц в памяти
	int clock_hand; // Текущая позиция стрелки
} ClockSweep;

// Инициализация Clock Sweep с заданным размером буфера
void clock_sweep_init(ClockSweep* cs, int frame_count);

// Симуляция Clock Sweep на последовательности обращений
SimulationResult clock_sweep_simulate(int page_references[], int reference_count, int frame_count);

// Обработка одного обращения к странице
bool clock_sweep_access(ClockSweep* cs, int page);

// Очистка ресурсов
void clock_sweep_destroy(ClockSweep* cs);

// Получить текущее состояние буфера в виде строки
void clock_sweep_get_state(ClockSweep* cs, char* buffer, int buffer_size);

SimulationResult clock_sweep_simulate_silent(int page_references[], int reference_count, int frame_count);

#endif
