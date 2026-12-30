struct Point {
  double x;
  int count[4];
};
int size(int number);

struct Shape {
  static const int sides = 4;
  int number;
  double limit;
  void expressions(int *pointer, Point *point);
};

void Shape::expressions(int *pointer, Point *point) {
  (void)(limit > 0.5);
#pragma acc parallel if(limit > 0.5)
  ;
  (void)(limit < 1.5f || limit > 1e3);
#pragma acc parallel if(limit < 1.5f || limit > 1e3)
  ;
  (void)(1'024.2'5 + 12'5e-1'0 + 1'0.5E+2f + 0x1'0);
#pragma acc parallel if(1'024.2'5 + 12'5e-1'0 + 1'0.5E+2f + 0x1'0)
  ;
  (void)(.5 + 2.);
#pragma acc parallel if(.5 + 2.)
  ;
  (void)('a');
#pragma acc parallel if('a')
  ;
  (void)('\x41' + '\n');
#pragma acc parallel if('\x41' + '\n')
  ;
  (void)("text"[1]);
#pragma acc parallel if("text"[1])
  ;
  (void)("a\tb\x01c");
#pragma acc parallel if("a\tb\x01c")
  ;
  (void)(sizeof(double) * number);
#pragma acc parallel if(sizeof(double) * number)
  ;
  (void)(sizeof number);
#pragma acc parallel if(sizeof number)
  ;
  (void)(sizeof point->count);
#pragma acc parallel if(sizeof point->count)
  ;
  (void)(sizeof(unsigned long long));
#pragma acc parallel if(sizeof(unsigned long long))
  ;
  (void)((int)limit);
#pragma acc parallel if((int)limit)
  ;
  (void)((unsigned long)number << 3);
#pragma acc parallel if((unsigned long)number << 3)
  ;
  (void)((const char *)pointer);
#pragma acc parallel if((const char *)pointer)
  ;
  (void)(pointer != (int *)0);
#pragma acc parallel if(pointer != (int *)0)
  ;
  (void)(0x10u);
#pragma acc parallel if(0x10u)
  ;
  (void)(010 + 0xFFFFFFFF + 0b101);
#pragma acc parallel if(010 + 0xFFFFFFFF + 0b101)
  ;
  (void)(4000000000 * 1ul);
#pragma acc parallel if(4000000000 * 1ul)
  ;
  (void)(18446744073709551615u);
#pragma acc parallel if(18446744073709551615u)
  ;
  (void)((number, limit));
#pragma acc parallel if((number, limit))
  ;
  (void)((number > 2 ? 1 : 2) + 1);
#pragma acc parallel if((number > 2 ? 1 : 2) + 1)
  ;
  (void)(point->x);
#pragma acc parallel if(point->x)
  ;
  (void)(point[1].count[2]);
#pragma acc parallel if(point[1].count[2])
  ;
  (void)((*point).count);
#pragma acc parallel if((*point).count)
  ;
  (void)(*pointer & 3);
#pragma acc parallel if(*pointer & 3)
  ;
  (void)(&number);
#pragma acc parallel if(&number)
  ;
  (void)(-number + ~number - +number);
#pragma acc parallel if(-number + ~number - +number)
  ;
  (void)(!number);
#pragma acc parallel if(!number)
  ;
  (void)(number++);
#pragma acc parallel if(number++)
  ;
  (void)(--number);
#pragma acc parallel if(--number)
  ;
  (void)(number += 2);
#pragma acc parallel if(number += 2)
  ;
  (void)(pointer = &number);
#pragma acc parallel if(pointer = &number)
  ;
  (void)(size(number) % 7);
#pragma acc parallel if(size(number) % 7)
  ;
  (void)(size(size(number) + 1));
#pragma acc parallel if(size(size(number) + 1))
  ;
  (void)(number == 1 && limit);
#pragma acc parallel if(number == 1 && limit)
  ;
  (void)(true);
#pragma acc parallel if(true)
  ;
  (void)((bool)number);
#pragma acc parallel if((bool)number)
  ;
  (void)(nullptr == pointer);
#pragma acc parallel if(nullptr == pointer)
  ;
  (void)(!nullptr);
#pragma acc parallel if(!nullptr)
  ;
  (void)(number > 2 ? pointer : nullptr);
#pragma acc parallel if(number > 2 ? pointer : nullptr)
  ;
  (void)(static_cast<double>(number));
#pragma acc parallel if(static_cast<double>(number))
  ;
  (void)(reinterpret_cast<unsigned char *>(pointer)[0]);
#pragma acc parallel if(reinterpret_cast<unsigned char *>(pointer)[0])
  ;
  (void)(const_cast<const int *>(pointer));
#pragma acc parallel if(const_cast<const int *>(pointer))
  ;
  (void)(this->number);
#pragma acc parallel if(this->number)
  ;
  (void)(number + this->limit);
#pragma acc parallel if(number + this->limit)
  ;
}
