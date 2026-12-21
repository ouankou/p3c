// A parameter type written with a qualifier in a function type, as in a
// pointer to function, a pointer to member function or a typedef of one,
// keeps that type's source parameters in the function type.  Deleting the
// AST deletes them with the type.

struct rex_doc {
  typedef float Kind;
};

class rex_parser {
public:
  typedef void (rex_parser::*Handler)(rex_doc::Kind kind);
  void rex_run(rex_doc::Kind kind) { (this->*m_handler)(kind); }
  void rex_ignore(rex_doc::Kind) {}
  Handler m_handler = &rex_parser::rex_ignore;
};

typedef void (*rex_callback)(rex_doc::Kind kind);
void (*rex_pointer)(rex_doc::Kind) = nullptr;

int main() {
  rex_parser parser;
  parser.rex_run(1.0f);
  return rex_pointer == nullptr ? 0 : 1;
}
