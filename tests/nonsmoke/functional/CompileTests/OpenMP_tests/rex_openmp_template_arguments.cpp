// Names with template arguments that are values, in ordinary code and in
// clauses
constexpr int N = 1, M = 1;
template <int N> struct Box {
  static constexpr int count = N;
  enum { value = N };
  using type = char[N];
  static int sum(int);
  template <int M> static long add(int);
  template <int M> struct Inner {
    static int count;
  };
};
template <class T, int N = 2> struct Pair {
  static T first;
  static int second;
};
template <int N> constexpr int number = N;
template <int N> long plus(int);

template <class T, int K> int depends(T t, int n) {
  (void)(Box<K>::count);
#pragma omp parallel if (Box<K>::count)
  ;
  (void)(Box<K>::count);
#pragma acc parallel if (Box<K>::count)
  ;
  (void)(Box<K + 1>::count + n);
#pragma omp parallel if (Box<K + 1>::count + n)
  ;
  (void)(Box<K + 1>::count + n);
#pragma acc parallel if (Box<K + 1>::count + n)
  ;
  (void)(::Box<K>::count > 1);
#pragma omp parallel if (::Box<K>::count > 1)
  ;
  (void)(::Box<K>::count > 1);
#pragma acc parallel if (::Box<K>::count > 1)
  ;
  (void)(Box<-K>::count);
#pragma omp parallel if (Box<-K>::count)
  ;
  (void)(Box<-K>::count);
#pragma acc parallel if (Box<-K>::count)
  ;
  (void)(Box<N + K>::sum(n));
#pragma omp parallel if (Box<N + K>::sum(n))
  ;
  (void)(Box<N + K>::sum(n));
#pragma acc parallel if (Box<N + K>::sum(n))
  ;
  (void)(Box<K>::template add<M>(n));
#pragma omp parallel if (Box<K>::template add<M>(n))
  ;
  (void)(Box<K>::template add<M>(n));
#pragma acc parallel if (Box<K>::template add<M>(n))
  ;
  (void)(Box<K>::template Inner<2>::count);
#pragma omp parallel if (Box<K>::template Inner<2>::count)
  ;
  (void)(Box<K>::template Inner<2>::count);
#pragma acc parallel if (Box<K>::template Inner<2>::count)
  ;
  (void)(sizeof(typename Box<K>::type));
#pragma omp parallel if (sizeof(typename Box<K>::type))
  ;
  (void)(sizeof(typename Box<K>::type));
#pragma acc parallel if (sizeof(typename Box<K>::type))
  ;
  (void)(sizeof(Box<K>));
#pragma omp parallel if (sizeof(Box<K>))
  ;
  (void)(sizeof(Box<K>));
#pragma acc parallel if (sizeof(Box<K>))
  ;
  (void)(Pair<T, K>::first);
#pragma omp parallel if (Pair<T, K>::first)
  ;
  (void)(Pair<T, K>::first);
#pragma acc parallel if (Pair<T, K>::first)
  ;
  (void)(Pair<T>::first);
#pragma omp parallel if (Pair<T>::first)
  ;
  (void)(Pair<T>::first);
#pragma acc parallel if (Pair<T>::first)
  ;
  (void)(Pair<int, K>::second);
#pragma omp parallel if (Pair<int, K>::second)
  ;
  (void)(Pair<int, K>::second);
#pragma acc parallel if (Pair<int, K>::second)
  ;
  (void)(number<K>);
#pragma omp parallel if (number<K>)
  ;
  (void)(number<K>);
#pragma acc parallel if (number<K>)
  ;
  (void)(number<K> + n);
#pragma omp parallel if (number<K> + n)
  ;
  (void)(number<K> + n);
#pragma acc parallel if (number<K> + n)
  ;
  (void)(plus<K>(n));
#pragma omp parallel if (plus<K>(n))
  ;
  (void)(plus<K>(n));
#pragma acc parallel if (plus<K>(n))
  ;
  return 0;
}

int known(int n) {
  (void)(Box<3>::count);
#pragma omp parallel if (Box<3>::count)
  ;
  (void)(Box<3>::count);
#pragma acc parallel if (Box<3>::count)
  ;
  (void)(Box<N + 2>::count + n);
#pragma omp parallel if (Box<N + 2>::count + n)
  ;
  (void)(Box<N + 2>::count + n);
#pragma acc parallel if (Box<N + 2>::count + n)
  ;
  (void)(::Box<3>::value);
#pragma omp parallel if (::Box<3>::value)
  ;
  (void)(::Box<3>::value);
#pragma acc parallel if (::Box<3>::value)
  ;
  (void)(Pair<int, 2>::second);
#pragma omp parallel if (Pair<int, 2>::second)
  ;
  (void)(Pair<int, 2>::second);
#pragma acc parallel if (Pair<int, 2>::second)
  ;
  (void)(Pair<long, 3>::first + 1);
#pragma omp parallel if (Pair<long, 3>::first + 1)
  ;
  (void)(Pair<long, 3>::first + 1);
#pragma acc parallel if (Pair<long, 3>::first + 1)
  ;
  (void)(Box<3>::Inner<2>::count);
#pragma omp parallel if (Box<3>::Inner<2>::count)
  ;
  (void)(Box<3>::Inner<2>::count);
#pragma acc parallel if (Box<3>::Inner<2>::count)
  ;
  (void)(sizeof(Box<3>::type));
#pragma omp parallel if (sizeof(Box<3>::type))
  ;
  (void)(sizeof(Box<3>::type));
#pragma acc parallel if (sizeof(Box<3>::type))
  ;
  (void)(Box<2>::count == Box<3>::count);
#pragma omp parallel if (Box<2>::count == Box<3>::count)
  ;
  (void)(Box<2>::count == Box<3>::count);
#pragma acc parallel if (Box<2>::count == Box<3>::count)
  ;
  return 0;
}
