// The outlined loop's body is split by a preprocessor conditional.  The
// outliner rewrites the conditional's opening directive, and that rewritten
// record must move with the original file when the file is copied for the
// outlined library (use_dlopen with copy_orig_file).
#define REX_ONE_LEVEL 1

int rex_sum(int rex_limit) {
  int rex_result = 0;
#pragma rose_outline
  for (int rex_i = 1; rex_i <= rex_limit; rex_i++)
#if !REX_ONE_LEVEL
    for (int rex_j = 1; rex_j <= rex_limit; rex_j++)
      rex_result += rex_i * rex_j;
#else
    rex_result += rex_i;
#endif
  return rex_result;
}

int main() { return rex_sum(6) == 21 ? 0 : 1; }
