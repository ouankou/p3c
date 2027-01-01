#ifndef ROSE_StringUtility_Escape_H
#define ROSE_StringUtility_Escape_H

#include "rosedll.h"

#include <string>

ROSE_UTIL_API std::string escapeString(const std::string &s);

namespace Rose {
namespace StringUtility {

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                      Character-escaping functions
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/** Escapes HTML special characters.
 *
 *  Replaces "<", ">", and "&" with HTML character names and returns the result.
 *
 * @return Escaped string. */
ROSE_UTIL_API std::string htmlEscape(const std::string &);

/** Escapes characters that are special to C/C++.
 *
 *  Replaces special characters in the input so that it is suitable for the
 * contents of a C string literal (if `context` is a double quote character) or
 * the contents of a C character constant (if `context` is a single quote). That
 * is, things like double quotes, line-feeds, tabs, non-printables, etc. are
 * replace by their C backslash escaped versions. Returns the resulting string.
 *
 *  Note that if the first argument is a string then the context defaults to
 * string literals, and if the first argument is a single character then the
 * context defaults to character literals. Although this is usually what one
 * wants, it's possible to change the context in both situations.
 *
 * @param context Quote character selecting string or character escaping.
 * @return Escaped string.
 *
 * @{ */
ROSE_UTIL_API std::string cEscape(const std::string &, char context = '"');
ROSE_UTIL_API std::string cEscape(char, char context = '\'');
/** @} */

/** Escapes characters that are special to the Bourne shell.
 *
 *  Assumes that the context is outside of any quoting and possibly adds quotes.
 *
 * @return Escaped string. */
ROSE_UTIL_API std::string bourneEscape(const std::string &);

/** Escapes characters that are special inside a JSON string.
 *
 *  Assumes that the provided string is already inside double quotes; no
 * additional quotes are added to the return value.
 *
 * @return Escaped string. */
ROSE_UTIL_API std::string jsonEscape(const std::string &);

/** Escapes characters that are special in CSV tables.
 *
 *  Assumes that the context is outside of any quoting and possibly adds quotes.
 * See RFC 4180 for details.
 *
 * @return Escaped string. */
ROSE_UTIL_API std::string csvEscape(const std::string &);

/** Escapes line feeds as `\l` and double quotes for DOT labels. */
ROSE_UTIL_API std::string
escapeNewlineAndDoubleQuoteCharacters(const std::string &);

} // namespace StringUtility
} // namespace Rose

#endif
