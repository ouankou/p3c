// The function that a built-in operator uses for operands with several
// conversion functions
namespace built_in_operators {
enum Color { red, green };
enum class Shade { dark, light };
enum Level { low, high };
bool operator==(Level, Level);
long operator|(Level, Level);
struct Record {
  int first;
  int second;
};
struct Address {
  operator int *() const;
  operator int() const;
};
struct Text {
  operator char *();
  operator const char *() const;
};
struct Wide {
  operator long() const;
};
struct Small {
  operator short() const;
};
using Triple = int[3];
struct Table {
  operator Triple &();
};
struct Paint {
  operator Color() const;
};
struct Tint {
  operator Shade() const;
};
struct Field {
  operator int Record::*() const;
};
struct Base {
  operator int() const;
};
struct Derived : Base {
  operator int *() const;
};
struct Hiding : Base {
  operator int();
};
struct Wrapped {
  Wrapped(const Wide &);
};
char operator+(Wrapped, float);
struct Changed {
  operator int &();
  operator double *&();
};
struct Mixed {
  operator int &();
  operator long() const;
};

void pointers(Address address, Text text, const Text constant, Table table,
              Derived derived, const int *reader, int number) {
  (void)(*address);
#pragma omp parallel if(*address)
  ;
  (void)(*address);
#pragma acc parallel if(*address)
  ;
  (void)(address[1]);
#pragma omp parallel if(address[1])
  ;
  (void)(address[1]);
#pragma acc parallel if(address[1])
  ;
  (void)(address + 1);
#pragma omp parallel if(address + 1)
  ;
  (void)(address + 1);
#pragma acc parallel if(address + 1)
  ;
  (void)(1 + address);
#pragma omp parallel if(1 + address)
  ;
  (void)(1 + address);
#pragma acc parallel if(1 + address)
  ;
  (void)(-address);
#pragma omp parallel if(-address)
  ;
  (void)(-address);
#pragma acc parallel if(-address)
  ;
  (void)(~address);
#pragma omp parallel if(~address)
  ;
  (void)(~address);
#pragma acc parallel if(~address)
  ;
  (void)(address % 2);
#pragma omp parallel if(address % 2)
  ;
  (void)(address % 2);
#pragma acc parallel if(address % 2)
  ;
  (void)(address == 1);
#pragma omp parallel if(address == 1)
  ;
  (void)(address == 1);
#pragma acc parallel if(address == 1)
  ;
  (void)(address == 0);
#pragma omp parallel if(address == 0)
  ;
  (void)(address == 0);
#pragma acc parallel if(address == 0)
  ;
  (void)(address == reader);
#pragma omp parallel if(address == reader)
  ;
  (void)(address == reader);
#pragma acc parallel if(address == reader)
  ;
  (void)(address < reader);
#pragma omp parallel if(address < reader)
  ;
  (void)(address < reader);
#pragma acc parallel if(address < reader)
  ;
  (void)(*text);
#pragma omp parallel if(*text)
  ;
  (void)(*text);
#pragma acc parallel if(*text)
  ;
  (void)(text[1]);
#pragma omp parallel if(text[1])
  ;
  (void)(text[1]);
#pragma acc parallel if(text[1])
  ;
  (void)(text + 1);
#pragma omp parallel if(text + 1)
  ;
  (void)(text + 1);
#pragma acc parallel if(text + 1)
  ;
  (void)(*constant);
#pragma omp parallel if(*constant)
  ;
  (void)(*constant);
#pragma acc parallel if(*constant)
  ;
  (void)(constant[number]);
#pragma omp parallel if(constant[number])
  ;
  (void)(constant[number]);
#pragma acc parallel if(constant[number])
  ;
  (void)(constant == text);
#pragma omp parallel if(constant == text)
  ;
  (void)(constant == text);
#pragma acc parallel if(constant == text)
  ;
  (void)(*table);
#pragma omp parallel if(*table)
  ;
  (void)(*table);
#pragma acc parallel if(*table)
  ;
  (void)(table[1]);
#pragma omp parallel if(table[1])
  ;
  (void)(table[1]);
#pragma acc parallel if(table[1])
  ;
  (void)(table + 1);
#pragma omp parallel if(table + 1)
  ;
  (void)(table + 1);
#pragma acc parallel if(table + 1)
  ;
  (void)(number[table]);
#pragma omp parallel if(number[table])
  ;
  (void)(number[table]);
#pragma acc parallel if(number[table])
  ;
  (void)(number[text]);
#pragma omp parallel if(number[text])
  ;
  (void)(number[text]);
#pragma acc parallel if(number[text])
  ;
  (void)(&number[text]);
#pragma omp parallel if(&number[text])
  ;
  (void)(&number[text]);
#pragma acc parallel if(&number[text])
  ;
  (void)(*derived);
#pragma omp parallel if(*derived)
  ;
  (void)(*derived);
#pragma acc parallel if(*derived)
  ;
  (void)(~derived);
#pragma omp parallel if(~derived)
  ;
  (void)(~derived);
#pragma acc parallel if(~derived)
  ;
  (void)(derived[number]);
#pragma omp parallel if(derived[number])
  ;
  (void)(derived[number]);
#pragma acc parallel if(derived[number])
  ;
  (void)(derived * 2);
#pragma omp parallel if(derived * 2)
  ;
  (void)(derived * 2);
#pragma acc parallel if(derived * 2)
  ;
}

void numbers(Wide wide, Small small, Hiding hiding, int number) {
  (void)(wide + 1);
#pragma omp parallel if(wide + 1)
  ;
  (void)(wide + 1);
#pragma acc parallel if(wide + 1)
  ;
  (void)(wide + 1u);
#pragma omp parallel if(wide + 1u)
  ;
  (void)(wide + 1u);
#pragma acc parallel if(wide + 1u)
  ;
  (void)(wide + small);
#pragma omp parallel if(wide + small)
  ;
  (void)(wide + small);
#pragma acc parallel if(wide + small)
  ;
  (void)(small + small);
#pragma omp parallel if(small + small)
  ;
  (void)(small + small);
#pragma acc parallel if(small + small)
  ;
  (void)(-small);
#pragma omp parallel if(-small)
  ;
  (void)(-small);
#pragma acc parallel if(-small)
  ;
  (void)(+small);
#pragma omp parallel if(+small)
  ;
  (void)(+small);
#pragma acc parallel if(+small)
  ;
  (void)(~small);
#pragma omp parallel if(~small)
  ;
  (void)(~small);
#pragma acc parallel if(~small)
  ;
  (void)(small << wide);
#pragma omp parallel if(small << wide)
  ;
  (void)(small << wide);
#pragma acc parallel if(small << wide)
  ;
  (void)(wide << small);
#pragma omp parallel if(wide << small)
  ;
  (void)(wide << small);
#pragma acc parallel if(wide << small)
  ;
  (void)(hiding + 1);
#pragma omp parallel if(hiding + 1)
  ;
  (void)(hiding + 1);
#pragma acc parallel if(hiding + 1)
  ;
  (void)(number ? wide : 1);
#pragma omp parallel if(number ? wide : 1)
  ;
  (void)(number ? wide : 1);
#pragma acc parallel if(number ? wide : 1)
  ;
  (void)(number ? small : 1);
#pragma omp parallel if(number ? small : 1)
  ;
  (void)(number ? small : 1);
#pragma acc parallel if(number ? small : 1)
  ;
}

void enumerations(Paint paint, Tint tint, Level level, Level other) {
  (void)(paint == red);
#pragma omp parallel if(paint == red)
  ;
  (void)(paint == red);
#pragma acc parallel if(paint == red)
  ;
  (void)(paint + 1);
#pragma omp parallel if(paint + 1)
  ;
  (void)(paint + 1);
#pragma acc parallel if(paint + 1)
  ;
  (void)(~paint);
#pragma omp parallel if(~paint)
  ;
  (void)(~paint);
#pragma acc parallel if(~paint)
  ;
  (void)(paint < green);
#pragma omp parallel if(paint < green)
  ;
  (void)(paint < green);
#pragma acc parallel if(paint < green)
  ;
  (void)(tint == Shade::dark);
#pragma omp parallel if(tint == Shade::dark)
  ;
  (void)(tint == Shade::dark);
#pragma acc parallel if(tint == Shade::dark)
  ;
  (void)(tint < Shade::light);
#pragma omp parallel if(tint < Shade::light)
  ;
  (void)(tint < Shade::light);
#pragma acc parallel if(tint < Shade::light)
  ;
  (void)(level == other);
#pragma omp parallel if(level == other)
  ;
  (void)(level == other);
#pragma acc parallel if(level == other)
  ;
  (void)(level | other);
#pragma omp parallel if(level | other)
  ;
  (void)(level | other);
#pragma acc parallel if(level | other)
  ;
  (void)(level | 1);
#pragma omp parallel if(level | 1)
  ;
  (void)(level | 1);
#pragma acc parallel if(level | 1)
  ;
  (void)(level + 1);
#pragma omp parallel if(level + 1)
  ;
  (void)(level + 1);
#pragma acc parallel if(level + 1)
  ;
  (void)(level == 1);
#pragma omp parallel if(level == 1)
  ;
  (void)(level == 1);
#pragma acc parallel if(level == 1)
  ;
}

void members(Field field, Record *record) {
  (void)(field == &Record::first);
#pragma omp parallel if(field == &Record::first)
  ;
  (void)(field == &Record::first);
#pragma acc parallel if(field == &Record::first)
  ;
  (void)(field != 0);
#pragma omp parallel if(field != 0)
  ;
  (void)(field != 0);
#pragma acc parallel if(field != 0)
  ;
}

void competition(Wide wide, Changed changed, Mixed mixed, double real) {
  (void)(wide + 1);
#pragma omp parallel if(wide + 1)
  ;
  (void)(wide + 1);
#pragma acc parallel if(wide + 1)
  ;
  (void)(wide + real);
#pragma omp parallel if(wide + real)
  ;
  (void)(wide + real);
#pragma acc parallel if(wide + real)
  ;
  (void)(changed += real);
#pragma omp parallel if(changed += real)
  ;
  (void)(changed += real);
#pragma acc parallel if(changed += real)
  ;
  (void)(changed *= 2);
#pragma omp parallel if(changed *= 2)
  ;
  (void)(changed *= 2);
#pragma acc parallel if(changed *= 2)
  ;
  (void)(changed <<= 1);
#pragma omp parallel if(changed <<= 1)
  ;
  (void)(changed <<= 1);
#pragma acc parallel if(changed <<= 1)
  ;
  (void)(mixed += 1);
#pragma omp parallel if(mixed += 1)
  ;
  (void)(mixed += 1);
#pragma acc parallel if(mixed += 1)
  ;
  (void)(++mixed);
#pragma omp parallel if(++mixed)
  ;
  (void)(++mixed);
#pragma acc parallel if(++mixed)
  ;
  (void)(mixed + 1);
#pragma omp parallel if(mixed + 1)
  ;
  (void)(mixed + 1);
#pragma acc parallel if(mixed + 1)
  ;
}
}
