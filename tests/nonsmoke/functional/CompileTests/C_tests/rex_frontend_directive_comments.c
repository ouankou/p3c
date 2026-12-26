// Comments in directives. The test expects each comment once and in order, so
// they are numbered: C1.
#include <stddef.h> /* C2
  C3 */
#pragma GCC /* C4 */ diagnostic push // C5
#pragma rex_note /* C6
  C7 */ end    /* C8 */

/* C9 */ #define THREADS /* C10
  C11 */ 2 /* C12
  C13 */
#define TOTAL /* C14 */ 6 // C15
#undef UNUSED /* C16
  C17 */
#if THREADS == /* C18
  C19 */ 2
#ifdef UNUSED // C20
#error /* C21 */
#else /* C22
  C23 */
#define INITIAL 0 // C24
#endif // C25
#endif /* C26
  C27 */

int sum(int n) {
  int total = INITIAL;
  // C28
#pragma omp parallel /* C29 */ num_threads(THREADS) /* C30 */ \
    reduction(+ /* C31 */ : total) // C32
  {
#pragma omp for /* C33 \
  C34 */
    // C35
    for (int i = 0; i < n; i++)
      total += i;
#pragma omp barrier // C36
#pragma rex_note doesn't end // C37
  }
  /* C38 */
  return total;
}
#pragma GCC diagnostic pop // C39
#/* C40 */pragma rex_note end

int main(void) { return sum(4) != TOTAL; }
