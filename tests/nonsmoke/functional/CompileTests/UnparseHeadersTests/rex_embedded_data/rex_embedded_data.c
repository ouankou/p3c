// Files in different directories that embed data of the same name
#include "first/rex_embedded_first.h"
#include "second/rex_embedded_second.h"

static const char own[] = {
#embed "data.txt"
};

static const int nothing[] = {1,
#embed "empty.txt" if_empty(5, 6)
};

#if !__has_embed("source.txt")
#error "source.txt is next to this file"
#endif

char other(void);

int main(void) {
  return own[0] == '0' && first[0] == '1' && second[0] == '2' &&
                 neighbor[0] == '1' && second_has_data && other() == '3' &&
                 sizeof nothing == 3 * sizeof(int) && nothing[2] == 6
             ? 0
             : 1;
}
