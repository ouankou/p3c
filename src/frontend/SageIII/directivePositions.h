#ifndef DIRECTIVE_POSITIONS_H
#define DIRECTIVE_POSITIONS_H

class SgNode;
class SgPragmaDeclaration;
class SgStatement;

// Positions and comments of the statements that directives become

// Gives a node the start or the end of another one in the source. A directive
// ends with its body.
void copyStartFileInfo(SgNode *source, SgNode *node);
void copyEndFileInfo(SgNode *source, SgNode *node);

// Marks a new statement for the output. Without a position, it counts as a
// part of a transformation.
void initializeDirectiveStatement(SgStatement *statement);

// Gives the statement, and a directive that is its body, the position of the
// pragma.
void placeAtPragma(SgPragmaDeclaration *pragma, SgStatement *statement);

// Puts the statement at the place of the pragma, together with the comments and
// preprocessor directives before it. Those behind it belong to the body.
void replacePragma(SgPragmaDeclaration *pragma, SgStatement *statement);

#endif
