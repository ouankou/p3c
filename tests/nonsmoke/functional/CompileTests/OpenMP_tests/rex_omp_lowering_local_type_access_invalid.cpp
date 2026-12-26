class Host {
  int secret = 5;

public:
  int method();
};

int Host::method() {
  struct Local {
    int get(Host &host) { return host.secret; }
  } local;
  int result = 0;
#pragma omp parallel num_threads(1) shared(local, result)
  result = local.get(*this);
  return result;
}
