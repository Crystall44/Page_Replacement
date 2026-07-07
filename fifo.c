#include <stdio.h>
#include <string.h>
#include "fifo.h"

// Инициализация структуры FIFO
// Очищает буфер фреймов и кольцевую очередь, устанавливает начальные индексы
void fifo_init(FIFO* fifo, int frame_count) {
	fifo->frame_count = frame_count;
	fifo->queue_front = 0; // Индекс элемента, пришедшего раньше всех
	fifo->queue_rear = -1; // Индекс последнего добавленного элемента
	fifo->queue_size = 0;  // Текущее число занятых фреймов

	for (int i = 0; i < frame_count; i++) {
		fifo->frames[i] = -1; // -1 означает пустой фрейм
		fifo->queue[i] = -1;
	}
}

// Обработка одного обращения к странице page
bool fifo_access(FIFO* fifo, int page) {
	// 1. Проверяем, есть ли страница в буфере (попадание)
	for (int i = 0; i < fifo->frame_count; i++) {
		if (fifo->frames[i] == page) {
			return true; // Страница уже в памяти, вытеснение не требуется
		}
	}

	// 2. Промах - необходимо разместить страницу в буфере

	// 2a. Есть свободный фрейм - просто занимаем его
	if (fifo->queue_size < fifo->frame_count) {
		// Ищем первый свободный фрейм (помечен -1)
		for (int i = 0; i < fifo->frame_count; i++) {
			if (fifo->frames[i] == -1) {
				fifo->frames[i] = page;
				break;
			}
		}

		// Добавляем новую страницу в конец кольцевой очереди
		fifo->queue_rear = (fifo->queue_rear + 1) % fifo->frame_count;

		fifo->queue[fifo->queue_rear] = page;
		fifo->queue_size++;
	}

	// 2b. Свободных фреймов нет - вытесняем самую старую страницу
	else {
		// Жертва это страница из начала очереди (пришла раньше всех)
		int victim_page = fifo->queue[fifo->queue_front];

		// Находим фрейм с жертвой и заменяем на новую страницу
		for (int i = 0; i < fifo->frame_count; i++) {
			if (fifo->frames[i] == victim_page) {
				fifo->frames[i] = page;
				break;
			}
		}

		// Обновляем кольцевую очередь: замещаем элемент во front и сдвигаем оба указателя, так как теперь это самый новый элемент
		fifo->queue[fifo->queue_front] = page;

		fifo->queue_front = (fifo->queue_front + 1) % fifo->frame_count;
		fifo->queue_rear = (fifo->queue_rear + 1) % fifo->frame_count;

		fifo->queue[fifo->queue_rear] = page;
	}

	return false;
}


// Формирует строковое представление текущего состояния буфера
// Формат: [3 | 1 | 4 | -]  (Очередь FIFO: 3, 1, 4)
void fifo_get_state(FIFO* fifo, char* buffer, int buffer_size) {
	int pos = 0;

	// Буфер фреймов
	pos += snprintf(buffer + pos, buffer_size - pos, "[");

	for (int i = 0; i < fifo->frame_count; i++) {
		if (i > 0) {
			pos += snprintf(buffer + pos, buffer_size - pos, " | ");
		}
		if (fifo->frames[i] == -1) {
			pos += snprintf(buffer + pos, buffer_size - pos, "-");
		}
		else {
			pos += snprintf(buffer + pos, buffer_size - pos, "%d", fifo->frames[i]);
		}
	}

	// Очередь FIFO (порядок прихода страниц)
	pos += snprintf(buffer + pos, buffer_size - pos, "]  (Очередь FIFO: ");

	if (fifo->queue_size == 0) {
		pos += snprintf(buffer + pos, buffer_size - pos, "пуста");
	}
	else {
		int current = fifo->queue_front;

		for (int i = 0; i < fifo->queue_size; i++) {
			if (i > 0) {
				pos += snprintf(buffer + pos, buffer_size - pos, ", ");
			}

			pos += snprintf(buffer + pos, buffer_size - pos, "%d", fifo->queue[current]);
			current = (current + 1) % fifo->frame_count;
		}
	}

	pos += snprintf(buffer + pos, buffer_size - pos, ")");
}

// Очистка ресурсов FIFO
// В данной реализации динамическая память не используется, функция оставлена для единообразия интерфейса с другими алгоритмами
void fifo_destroy(FIFO* fifo) {
	(void)fifo; 
}

// Запуск полной симуляции FIFO на заданной строке запросов
// page_references[] - последовательность номеров страниц
SimulationResult fifo_simulate(int page_references[], int reference_count, int frame_count) {
	FIFO fifo;
	SimulationResult result;

	init_result(&result);
	fifo_init(&fifo, frame_count);

	printf("\nСимуляция FIFO (Фреймов: %d)\n", frame_count);
	printf("%-8s %-10s %-30s %s\n", "Шаг", "Страница", "Состояние буфера", "Результат");
	printf("--------------------------------------------------------------\n");

	for (int i = 0; i < reference_count; i++) {
		int page = page_references[i];
		bool hit = fifo_access(&fifo, page);

		// Обновляем статистику
		if (hit) {
			result.hits++;
		}
		else {
			result.page_faults++;
		}

		// Выводим текущий шаг в терминал
		char state[256];
		fifo_get_state(&fifo, state, sizeof(state));

		printf("%-8d %-10d %-30s %s\n", i + 1, page, state, hit ? "HIT" : "MISS");

		// Сохраняем снимок в лог для последующего анализа
		snprintf(result.steps_log[i], sizeof(result.steps_log[i]), "Шаг %d: Страница %d - %s | %s", i + 1, page, state, hit ? "HIT" : "MISS");
	}

	// Итоговая статистика
	result.total_steps = reference_count;
	result.hit_ratio = (double)result.hits / reference_count * 100.0;

	printf("\nРезультаты FIFO:\n");
	printf("Промахов: %d\n", result.page_faults);
	printf("Попаданий: %d\n", result.hits);
	printf("Процент попаданий: %.1f%%\n", result.hit_ratio);

	fifo_destroy(&fifo);
	return result;
}