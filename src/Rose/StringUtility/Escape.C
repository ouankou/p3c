#include "Rose/StringUtility/Escape.h"

#include "Rose/StringUtility/Replace.h"

#include "Rose/StringUtility/StringToNumber.h"

#include <cctype>

#include <cstdio>

#include <cstring>

#include <iomanip>

#include <sstream>

namespace Rose {
namespace StringUtility {

std::string htmlEscape(const std::string &s) {
  std::string s2;
  for (size_t i = 0; i < s.size(); ++i) {
    switch (s[i]) {
    case '<':
      s2 += "&lt;";
      break;
    case '>':
      s2 += "&gt;";
      break;
    case '&':
      s2 += "&amp;";
      break;
    default:
      s2 += s[i];
      break;
    }
  }
  return s2;
}

std::string cEscape(char ch, char context) {
  std::string result;
  switch (ch) {
  case '\a':
    result += "\\a";
    break;
  case '\b':
    result += "\\b";
    break;
  case '\t':
    result += "\\t";
    break;
  case '\n':
    result += "\\n";
    break;
  case '\v':
    result += "\\v";
    break;
  case '\f':
    result += "\\f";
    break;
  case '\r':
    result += "\\r";
    break;
  case '\"':
    if ('"' == context) {
      result += "\\\"";
    } else {
      result += ch;
    }
    break;
  case '\'':
    if ('\'' == context) {
      result += "\\'";
    } else {
      result += ch;
    }
    break;
  case '\\':
    result += "\\\\";
    break;
  default:
    if (isprint(static_cast<unsigned char>(ch))) {
      result += ch;
    } else {
      char buf[8];
      snprintf(buf, sizeof(buf), "\\%03o", (unsigned)(unsigned char)ch);
      result += buf;
    }
    break;
  }
  return result;
}

std::string cEscape(const std::string &s, char context) {
  std::string result;
  for (char ch : s)
    result += cEscape(ch, context);
  return result;
}

// The number of an escape sequence, up to max_digits digits behind position.
// Afterwards position is the one of the sequence's last character.
static unsigned long escapedNumber(const std::string &s, size_t &position,
                                   unsigned base, size_t max_digits) {
  unsigned long number = 0;
  while (max_digits-- > 0 && position + 1 < s.size() &&
         isxdigit(static_cast<unsigned char>(s[position + 1])) &&
         hexadecimalToInt(s[position + 1]) < base)
    number = number * base + hexadecimalToInt(s[++position]);
  return number;
}

// Like escapedNumber, for sequences that can have braces around the number
static unsigned long delimitedNumber(const std::string &s, size_t &position,
                                     unsigned base, size_t max_digits) {
  if (position + 1 == s.size() || s[position + 1] != '{')
    return escapedNumber(s, position, base, max_digits);
  ++position;
  const unsigned long number = escapedNumber(s, position, base, s.size());
  if (position + 1 < s.size() && s[position + 1] == '}')
    ++position;
  return number;
}

static std::string utf8(unsigned long character) {
  if (character < 0x80)
    return std::string(1, static_cast<char>(character));
  const int continuations = character < 0x800 ? 1 : character < 0x10000 ? 2 : 3;
  const unsigned long lead = 0xFF00 >> (continuations + 1) & 0xFF;
  std::string result(1,
                     static_cast<char>(lead | character >> 6 * continuations));
  for (int index = continuations - 1; index >= 0; --index)
    result += static_cast<char>(0x80 | (character >> 6 * index & 0x3F));
  return result;
}

std::string cUnescape(const std::string &s) {
  std::string result;
  for (size_t i = 0; i < s.size(); ++i) {
    if ('\\' == s[i] && i + 1 < s.size()) {
      ++i;
      switch (s[i]) {
      case 'a':
        result += '\a';
        break;
      case 'b':
        result += '\b';
        break;
      case 'e': // GNU
        result += '\033';
        break;
      case 'f':
        result += '\f';
        break;
      case 'n':
        result += '\n';
        break;
      case 'r':
        result += '\r';
        break;
      case 't':
        result += '\t';
        break;
      case 'v':
        result += '\v';
        break;
      case 'u':
        result += utf8(delimitedNumber(s, i, 16, 4));
        break;
      case 'U':
        result += utf8(escapedNumber(s, i, 16, 8));
        break;
      case 'x':
        result += static_cast<char>(delimitedNumber(s, i, 16, s.size()));
        break;
      case 'o':
        result += static_cast<char>(delimitedNumber(s, i, 8, 0));
        break;
      case '0':
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
        --i;
        result += static_cast<char>(escapedNumber(s, i, 8, 3));
        break;
      default: // a quote, a question mark or a backslash
        result += s[i];
      }
    } else {
      result += s[i];
    }
  }
  return result;
}

// Escaping special characters in shells is difficult. There are many classes of
// characters:
//
//   1. Characters that can appear unescaped and outside quotes (bare). They can
//   also appear unescaped inside single or
//      double quotes.  Most characters fall into this category.
//
//   2. Characters that must be escaped when outside quotes or (not escaped)
//   inside double or single quotes.  These are
//      characters like "*", "?", "=", "{", "}", "[", "]", etc. and consist of
//      most printable non-alphanumeric characters.
//
//   3. Characters that cannot be escaped by some shells. These are things like
//   non-printable control characters
//      and characters above 0177. The Bash shell has a special syntax for
//      escaping these in a C-like manner.
std::string bourneEscape(const std::string &s) {
  // If the string is empty it needs to be quoted.
  if (s.empty())
    return "''";

  // The presence of non-printing characters or single quotes trumps all others
  // and requires C-style quoting
  for (char ch : s) {
    if (!::isprint(static_cast<unsigned char>(ch)) || '\'' == ch)
      return "$'" + cEscape(s, '\'') + "'";
  }

  // If the string contains any shell meta characters or white space that must
  // be quoted then single-quote the entire string and escape backslashes.
  for (char ch : s) {
    if (!::isalnum(static_cast<unsigned char>(ch)) && !strchr("_-+./", ch))
      return "'" + Rose::StringUtility::replaceAllCopy(s, "\\", "\\\\") + "'";
  }

  // No quoting or escaping necessary
  return s;
}

std::string jsonEscape(const std::string &s) {
  std::string result;
  result.reserve(s.size());
  for (unsigned char ch : s) {
    switch (ch) {
    case '"':
      result += "\\\"";
      break;
    case '\\':
      result += "\\\\";
      break;
    case '\b':
      result += "\\b";
      break;
    case '\f':
      result += "\\f";
      break;
    case '\n':
      result += "\\n";
      break;
    case '\r':
      result += "\\r";
      break;
    case '\t':
      result += "\\t";
      break;
    default:
      if (ch < 0x20) {
        char buffer[7];
        snprintf(buffer, sizeof(buffer), "\\u%04x", ch);
        result += buffer;
      } else {
        result += ch;
      }
      break;
    }
  }
  return result;
}

std::string csvEscape(const std::string &s) {
  const std::string quote =
      s.find_first_of(",\r\n\"") == std::string::npos ? "" : "\"";
  return quote + Rose::StringUtility::replaceAllCopy(s, "\"", "\"\"") + quote;
}

std::string escapeNewlineAndDoubleQuoteCharacters(const std::string &X) {
  std::string result;
  for (char ch : X) {
    if (ch == '\n') {
      result += "\\l";
    } else if (ch == '"') {
      result += "\\\"";
    } else {
      result += ch;
    }
  }
  return result;
}

} // namespace StringUtility
} // namespace Rose

std::string escapeString(const std::string &s) {

  // DQ (2/4/2014): Note that this function can not be used on the asm strings
  // for the unparser.  When it can frequently work, the present of "\n" and
  // "\t" substrings causes the transformation to "\\n" and \\t" which is a bug
  // when used with the asmembler.  So a special version of this function that
  // does not process "\n" to "\\n" is defined in the unparser.  Note that we
  // still need to process '\n' to "\n" and this behavior is still preserved.
  // Test codes demonstrating this are in test2014_83-87.c.

  std::string result;
  for (size_t i = 0; i < s.length(); ++i) {
    switch (s[i]) {
    case '\\':
      result += "\\\\";
      break;
    case '"':
      result += "\\\"";
      break;
    case '\a':
      result += "\\a";
      break;
    case '\f':
      result += "\\f";
      break;
    case '\n':
      result += "\\n";
      break;
    case '\r':
      result += "\\r";
      break;
    case '\t':
      result += "\\t";
      break;
    case '\v':
      result += "\\v";
      break;
    default:
      if (isprint(static_cast<unsigned char>(s[i]))) {
        result.push_back(s[i]);
      } else {
        std::ostringstream stream;
        stream << '\\';
        stream << std::setw(3) << std::setfill('0') << std::oct
               << (unsigned)(unsigned char)(s[i]);
        result += stream.str();
      }
      break;
    }
  }
  return result;
}
