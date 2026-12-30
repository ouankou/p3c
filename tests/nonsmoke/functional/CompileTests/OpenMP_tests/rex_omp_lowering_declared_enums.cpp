// Enumerations without a definition in a program that is copied for a device

enum class opaque : short;
enum numbers : int;
struct outer {
  enum class inner : long;
  enum class later : char;
};
enum class outer::later : char { first = 1, second };
opaque *none = nullptr;

static opaque same(opaque value) { return value; }
template <typename T> static int size(T) { return sizeof(T); }

int main() {
  int sum = 0;
  int *allocated = new int(4); // also declares std::align_val_t
  numbers number{};
  outer::inner inner{};
#pragma omp target map(tofrom : sum) firstprivate(number, inner)
  {
    sum += sizeof(opaque) + sizeof(number) + sizeof(inner);
    sum += static_cast<int>(outer::later::second);
  }
  sum += *allocated;
  delete allocated;
  sum += size(same(opaque{})) + (none != nullptr);
  return sum != 2 + 4 + 8 + 2 + 4 + 2;
}
