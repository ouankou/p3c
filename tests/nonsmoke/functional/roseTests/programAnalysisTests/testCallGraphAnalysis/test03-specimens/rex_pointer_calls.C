// Calls through pointers to members and through pointers to pointers
struct Record {
  int (*call)(int);
  int (**second)(int);
  int method(int);
  int other(int, int);
};

int first(int value) { return value; }
int second(int value) { return value; }
int unrelated(int value, int other) { return value + other; }
int Record::method(int value) { return value; }
int Record::other(int value, int more) { return value + more; }

int pointerToPointer(int (**pointer)(int)) { return (**pointer)(1); }
int fieldOfPointers(Record &record) { return (*record.second)(1); }
int memberWithPointer(Record &record, int (*(Record::*member))(int)) {
  return (record.*member)(1);
}
int arrowWithPointer(Record *record, int (**(Record::*member))(int)) {
  return (**(record->*member))(1);
}
int memberFunction(Record &record, int (Record::*member)(int)) {
  return (record.*member)(1);
}
int referenceToPointer(Record *record, int (Record::*&member)(int, int)) {
  return (record->*member)(1, 2);
}
