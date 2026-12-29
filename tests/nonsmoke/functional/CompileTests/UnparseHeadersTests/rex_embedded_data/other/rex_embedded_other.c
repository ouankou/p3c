#if __has_embed("source.txt")
#error "source.txt is next to another source file"
#endif

char other(void) {
  const char data[] = {
#embed "data.txt"
  };
  return data[0];
}
