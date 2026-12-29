// Clang accepts #embed in C++, too.  An array of char can't be initialized with
// the integer 195 there.
constexpr char only[] = {
#embed "rex_frontend_embed_bytes.bin"
};
constexpr signed char behind[] = {
    1,
#embed "rex_frontend_embed_bytes.bin"
};
constexpr unsigned char part[] = {
#embed "rex_frontend_embed_bytes.bin" limit(3)
};
static_assert(sizeof(only) == 4 && only[2] == '\xc3' && only[3] == 10);
static_assert(sizeof(behind) == 5 && behind[3] == -61);
static_assert(sizeof(part) == 3 && part[2] == 195);

template <typename T> struct table {
  static constexpr T values[] = {
#embed "rex_frontend_embed_bytes.bin"
  };
};
static_assert(table<int>::values[2] == 195);

template <typename... T> constexpr int sum(T... values) {
  return (values + ...);
}

int main() {
  const int result = sum(
#embed "rex_frontend_embed_bytes.bin"
  );
  return result == 97 + 98 + 195 + 10 && table<unsigned char>::values[1] == 98
             ? 0
             : 1;
}
