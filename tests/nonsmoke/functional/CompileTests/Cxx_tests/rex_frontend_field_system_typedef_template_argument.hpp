#ifndef REX_FRONTEND_FIELD_SYSTEM_TYPEDEF_TEMPLATE_ARGUMENT_HPP
#define REX_FRONTEND_FIELD_SYSTEM_TYPEDEF_TEMPLATE_ARGUMENT_HPP

#pragma GCC system_header

namespace rex_system {
template <class C> struct basic_text {
  C first;
};
typedef basic_text<char> text;
} // namespace rex_system

#endif
