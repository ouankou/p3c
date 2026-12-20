// A linkage specification is spelled where the source writes it.  A block's
// braces spell the language once; a declaration inside them keeps only its own
// `extern`, and one that writes its own linkage keeps it, ahead of any
// template header.
extern "C" void rex_linkage_plain_function();
extern "C" int rex_linkage_plain_variable;
extern "C" int rex_linkage_plain_first, rex_linkage_plain_second;
extern "C++" template <class T> void rex_linkage_function_template(T);
extern "C++" template <class T> struct rex_linkage_class_template;
extern "C++" template <class T> T rex_linkage_variable_template;

extern "C" {
extern int rex_linkage_block_variable;
extern int rex_linkage_block_first, rex_linkage_block_second;
int rex_linkage_block_definition;
void rex_linkage_block_function();
extern "C" int rex_linkage_block_own_linkage;
extern "C++" {
extern int rex_linkage_nested_variable;
template <class T> extern void rex_linkage_nested_function_template(T);
template <class T> extern T rex_linkage_nested_variable_template;
}
}

namespace rex_linkage_namespace {
extern "C" {
extern int rex_linkage_namespace_variable;
}
} // namespace rex_linkage_namespace

int main() { return rex_linkage_block_definition; }
