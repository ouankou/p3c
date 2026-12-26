// Every file that defines `shared` has to declare the same type for it, and
// `own` is another function in every file.
inline int shared() {
  struct Shared {
    int value;
  } pair = {1};
#pragma omp parallel shared(pair)
  pair.value++;
  return pair.value;
}
static int own() {
  struct Own {
    int value;
  } pair = {1};
#pragma omp parallel shared(pair)
  pair.value++;
  return pair.value;
}
int use() { return shared() + own(); }
