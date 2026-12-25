#include <omp.h>

void rex_omp_lowering_task_detach_invalid(void) {
  omp_event_handle_t event;
#pragma omp task detach(event)
  omp_fulfill_event(event);
}
