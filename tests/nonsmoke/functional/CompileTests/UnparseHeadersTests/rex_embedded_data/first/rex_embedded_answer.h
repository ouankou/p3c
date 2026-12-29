#if __has_embed("only.txt") == __STDC_EMBED_FOUND__
enum { header_has_data = 1 };
#else
enum { header_has_data = 0 };
#endif
