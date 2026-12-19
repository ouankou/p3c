/* A comma-separated declaration can declare the same function more than
   once, before or after other declarators. */

int twice(int), twice(int);
int thrice(int), thrice(int), thrice(int);
int object, mixed(int), other_object, mixed(int);
int first(int), between(int), first(int);
static int local(int), local(int);

int declared(int);
int declared(int), declared(int);

int twice(int x) { return x; }
int thrice(int x) { return x; }
int mixed(int x) { return x; }
int first(int x) { return x; }
int between(int x) { return x; }
static int local(int x) { return x; }
int declared(int x) { return x; }

int block_scope(void) {
  int twice(int), twice(int);
  return twice(1);
}

int main(void) {
  return twice(0) + thrice(0) + mixed(object) + first(other_object) +
         between(0) + local(0) + declared(0) + block_scope() - 1;
}
