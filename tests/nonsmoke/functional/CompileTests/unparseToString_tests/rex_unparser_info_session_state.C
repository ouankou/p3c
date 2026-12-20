#include "rose.h"

int main() {
  SgUnparse_Info firstRoot;
  SgUnparse_Info secondRoot;
  SgUnparse_Info inherited(firstRoot);

  inherited.set_previousStatementUnparsedFromTokenStream(true);

  if (!firstRoot.get_previousStatementUnparsedFromTokenStream()) {
    return 1;
  }

  if (secondRoot.get_previousStatementUnparsedFromTokenStream()) {
    return 2;
  }

  SgUnparse_Info sibling(firstRoot);
  sibling.set_previousStatementUnparsedFromTokenStream(false);

  if (firstRoot.get_previousStatementUnparsedFromTokenStream()) {
    return 3;
  }

  return 0;
}
