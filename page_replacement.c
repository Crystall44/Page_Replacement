#include <string.h>
#include "page_replacement.h"

// Приводит структуру SimulationResult к начальному состоянию: обнуляет все счётчики и очищает строки лога
void init_result(SimulationResult* result) {
    result->page_faults = 0;
    result->hits = 0;
    result->hit_ratio = 0.0;
    result->total_steps = 0;
}
