/* The test driver adds a function with a parameter, and its prototype at the
   top of the file, then unparses the file from its token stream.  The new
   function's parameter scope has no source position of its own. */
int rex_value = 1;

int rex_read(void) { return rex_value; }
