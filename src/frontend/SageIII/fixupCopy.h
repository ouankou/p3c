namespace SageInterface {
void prepareTemplateParameterTypeCopy(const SgTemplateParameter *parameter,
                                      SgCopyHelp &help);
void prepareTemplateArgumentCopy(const SgTemplateArgument *argument,
                                 SgCopyHelp &help);
SgType *materializeTypeWithCopyMap(SgType *type, SgCopyHelp &help,
                                   bool copyOwnedSyntax = true);
} // namespace SageInterface
