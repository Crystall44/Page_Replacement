// Общий заголовочный файл
#ifndef PAGE_REPLACEMENT_H
#define PAGE_REPLACEMENT_H

#include <stdbool.h>

#define MAX_FRAMES 10 // Максимальное число буферных фреймов
#define MAX_PAGE_REFERENCES 100 // Максимальная длина строки запросов к страницам
#define MAX_PAGE_NUMBER 30 // Максимальный номер виртуальной страницы

// Общая структура для результата работы алгоритма
typedef struct {
	int page_faults; // число page faults (промахов, потребовавших подкачки)
	int hits; // число попаданий
	double hit_ratio; // доля попаданий в процентах
	char steps_log[MAX_PAGE_REFERENCES][512]; // текстовые снимки состояния буфера на каждом шаге
	int total_steps; // сколько всего обращений было обработано
} SimulationResult;

// Инициализация результата
void init_result(SimulationResult* result);

#endif