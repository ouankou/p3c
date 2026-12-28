// The first token behind a directive that writes __attribute__, too
#define ATTRIBUTE(name) __attribute__((name))
extern int first ATTRIBUTE(unused);
#define UNUSED __attribute__((unused))
extern int second UNUSED;

// Declarations that name their symbols
#define SYMBOL(name) __asm__(#name)
#define PREFIX "rex_"
extern int target __asm__("rex_symbol");
extern int plain __asm__("rex_symbol");
extern int with_attribute __asm__("rex_symbol") __attribute__((unused));
extern int by_macro SYMBOL(rex_symbol), two_strings __asm__("rex_"
                                                            "symbol");
extern int prefixed __asm__(PREFIX "symbol") /* ; */;
int answer(void) __asm__("rex_answer");
extern int same_answer(void) SYMBOL(rex_answer);

// Prototypes that end with a macro, and those whose macro has the semicolon
#define PURE_PROTOTYPE __attribute__((pure));
#define IDENTITY(text) text
#define NOTHING void
int square(int value) ATTRIBUTE(const);
int add(int a, int b)
    ATTRIBUTE(pure) ATTRIBUTE(cold) /* ; */ ;
int one(void) PURE_PROTOTYPE
int two(void) PURE_PROTOTYPE;
int IDENTITY(three(void));
int four(NOTHING) UNUSED;
