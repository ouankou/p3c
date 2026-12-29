// A header without a declaration
#if __has_embed("only.txt")
#define MACRO_HAS_DATA 1
#else
#define MACRO_HAS_DATA 0
#endif
