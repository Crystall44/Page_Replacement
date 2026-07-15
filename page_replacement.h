// Общий заголовочный файл
#ifndef PAGE_REPLACEMENT_H
#define PAGE_REPLACEMENT_H

#include <stdbool.h>

#define MAX_FRAMES 50 // Максимальное число буферных фреймов
#define MAX_PAGE_NUMBER 1000// Максимальный номер виртуальной страницы

// Общая структура для результата работы алгоритма
typedef struct {
	int page_faults; // число page faults (промахов, потребовавших подкачки)
	int hits; // число попаданий
	double hit_ratio; // доля попаданий в процентах
	int total_steps; // сколько всего обращений было обработано
} SimulationResult;

// Инициализация результата
void init_result(SimulationResult* result);

#endif