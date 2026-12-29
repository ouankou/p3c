static const char second[] = {
#embed "data.txt"
};
static const char neighbor[] = {
#embed "../first/data.txt"
};
#if __has_embed("data.txt") && !__has_embed("missing.txt")
enum { second_has_data = 1 };
#else
enum { second_has_data = 0 };
#endif
