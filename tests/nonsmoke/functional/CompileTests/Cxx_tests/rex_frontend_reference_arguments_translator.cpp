#include "rose.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

// The output has the parentheses of the input.

namespace {

size_t count(const std::string &file, const std::string &text) {
  std::ifstream stream(file);
  const std::string content{std::istreambuf_iterator<char>(stream), {}};
  size_t result = 0;
  for (size_t place = content.find(text); place != std::string::npos;
       place = content.find(text, place + 1))
    ++result;
  return result;
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  if (int status = backend(project))
    return status;

  SgFile *file = project->get_fileList().front();
  const std::string input = file->getFileName();
  const std::string output = file->get_unparse_output_filename();
  const size_t parentheses = count(output, "<(");
  std::cout << parentheses << " arguments in parentheses\n";
  return parentheses == count(input, "<(") && count(output, "<((") == 0 ? 0 : 1;
}
