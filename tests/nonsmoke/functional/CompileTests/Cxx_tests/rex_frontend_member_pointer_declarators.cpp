// Pointers to members whose type needs a declarator on both sides of the name
struct Record {
  int value;
  int (*call)(int);
  int list[3];
  int (**second)(int);
  int Record::*self;
  int (Record::*function)(int);
  int add(int amount) { return value + amount; }
};

int next(int value) { return value + 1; }
int (*pointer)(int) = next;

int (*(Record::*global_call))(int) = &Record::call;
int (Record::*global_list)[3] = &Record::list;

template <class Result, class Class, class Argument> struct Holder {
  Result (*(Class::*call))(Argument);
  Result (Class::*list)[3];
  Result (*(*(Class::*second)))(Argument);
};

template <class T> T apply(T (*(Record::*call))(T), Record &record, T value) {
  return (record.*call)(value);
}

int (*(Record::*choose(bool)))(int) { return &Record::call; }

int main() {
  Record record = {1, next, {1, 2, 3}, &pointer, &Record::value, &Record::add};
  int failures = 0;

  int (*(Record::*call))(int) = &Record::call;
  int (*(Record::**indirect))(int) = &call;
  int (Record::*list)[3] = &Record::list;
  failures += (record.*call)(2) != 3;
  failures += (record.**indirect)(1) != 2;
  failures += (record.*list)[1] != 2;
  failures += (record.*global_call)(0) != 1;
  failures += (record.*global_list)[2] != 3;

  typedef int (*(Record::*CallType))(int);
  typedef int (Record::*ListType)[3];
  CallType typed_call = call;
  ListType typed_list = list;
  failures += (record.*typed_call)(4) != 5;
  failures += (record.*typed_list)[0] != 1;

  Holder<int, Record, int> holder = {&Record::call, &Record::list,
                                     &Record::second};
  decltype(holder.call) copy = holder.call;
  failures += (record.*holder.call)(1) != 2;
  failures += (record.*holder.list)[1] != 2;
  failures += (*(record.*holder.second))(1) != 2;
  failures += (record.*copy)(1) != 2;

  int Record::*Record::*nested = &Record::self;
  int (Record::*(Record::*function))(int) = &Record::function;
  failures += record.*(record.*nested) != 1;
  failures += (record.*(record.*function))(2) != 3;

  int (*(Record::*const constant))(int) = &Record::call;
  int (*(Record::*table[2]))(int) = {&Record::call, &Record::call};
  int (*(Record::*&reference))(int) = table[0];
  failures += (record.*constant)(0) != 1;
  failures += (record.*table[1])(0) != 1;
  failures += (record.*reference)(0) != 1;

  auto lambda = [](int (*(Record::*call))(int), Record &record) {
    return (record.*call)(5);
  };
  failures += lambda(copy, record) != 6;
  failures += apply(&Record::call, record, 3) != 4;
  failures += (record.*choose(true))(1) != 2;
  failures += (record.*static_cast<int (*(Record::*))(int)>(copy))(0) != 1;
  failures += sizeof(int (*(Record::*))(int)) != sizeof(int Record::*);
  return failures;
}
