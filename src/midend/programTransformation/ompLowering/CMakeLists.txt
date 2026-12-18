add_library(xomp STATIC xomp.c)

install(TARGETS xomp
  ARCHIVE DESTINATION ${LIB_INSTALL_DIR})

install(FILES  omp_lowering.h libxomp.h rex_kmp.h
        DESTINATION ${INCLUDE_INSTALL_DIR})
