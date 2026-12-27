/* A reduction of an array whose number of elements does not fit into an int.
   The program is only compiled. */
extern unsigned char table[65536][32768];

void count(int n) {
#pragma omp parallel for reduction(+ : table)
  for (int i = 0; i < n; i++)
    table[i % 65536][i % 32768]++;
}

int main(void) { return 0; }
