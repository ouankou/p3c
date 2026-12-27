// Explicit instantiations with attributes behind their first token.
#define EXPORT __attribute__((__visibility__("default")))
template <typename C, typename I> void order(I, I, C);
extern template EXPORT void order<int &, char *>(char *, char *, int &);
extern template EXPORT void
order<int &, short *>(short *, short *, int &);

template <typename C, typename I> C count(I first, I last, C start) {
  for (; first != last; ++first)
    ++start;
  return start;
}
extern template EXPORT int count<int, char *>(char *, char *, int);
template EXPORT int count<int, char *>(char *, char *, int);
template EXPORT long
count<long, const char *>(const char *, const char *, long);

int main() {
  char text[] = "abc";
  return count(text, text + 3, 1) - 4;
}
