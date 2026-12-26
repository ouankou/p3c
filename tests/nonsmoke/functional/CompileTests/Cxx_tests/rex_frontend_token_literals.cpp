// The token stream has to have the complete text of the file.
#pragma rex_note don't stop, 5" wide, @here `and` \z

#if 0
This isn't "code.
#endif

#define QUOTE '"'
#define NOTE 1 // it's "open
#define RAW R"(two "lines"
  it's)"
#define SPLICED "a\
b" 'c'

const char *const raw = R"--(one )-" // two
  /* three */ )--";
const char *const encoded = u8"\"\\" "'";
const wchar_t *const wide = LR"(")";
const char *const from_macros[] = {RAW, "x" /* it's " */};
const char character = '\
c';
const char quotes[] = {QUOTE, '\'', '\\', '"'};
int größe = 1'000'000 + NOTE;
int $dollar = 2; // spliced \
  comment "

int main() {
#pragma rex_note don't "stop
  int spl\
iced = größe + $dollar;
  return spliced != 1000003 || raw[4] != ')' || wide[0] != L'"' ||
         from_macros[0][4] != '"' || character != 'c' || quotes[1] != '\'' ||
         encoded[0] != '"';
}
