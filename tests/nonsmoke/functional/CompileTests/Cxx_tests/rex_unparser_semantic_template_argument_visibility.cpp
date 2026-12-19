// A template argument held by a semantic declaration, such as a nonreal
// template-id or an implicit class instantiation, has no source-order
// position.  It sees every declaration of the scope that owns it, here the
// namespace member function it names.
namespace timing {
double wall(double *t = 0);
double cpu(double *t = 0);

template <double (*Clock)(double *)> class timer;
typedef timer<timing::wall> wall_timer;
typedef timer<cpu> cpu_timer;

template <double (*Clock)(double *)> class timer {
public:
  double now() const { return Clock(0); }
};
} // namespace timing

double timing::wall(double *) { return 2.0; }
double timing::cpu(double *) { return 1.0; }

int main() {
  timing::wall_timer w;
  timing::cpu_timer c;
  return static_cast<int>(w.now() + c.now()) - 3;
}
