// A system header isn't written, so its conditions stay as they are.
#if __has_embed("system.txt")
enum { system_has_data = 1 };
#else
enum { system_has_data = 0 };
#endif
