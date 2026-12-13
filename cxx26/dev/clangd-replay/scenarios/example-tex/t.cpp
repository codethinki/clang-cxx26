#include <tex.h>

constexpr double golden = tex!(\frac{1 + \sqrt{5}}{2});
double area(double d, double b) { return tex!(\frac{\pi}{4} d^2 + b); }
double product(double alpha, double beta) { return tex!(\alpha \cdot \beta); }
double split(double a, double c) { return tex!(4ac); }
double broken(double d) { return tex!(\frac{d}{0}); }
double pending(double d) { return tex!(\fr); }
double bare(double d) { return tex!(\); }
double inside(double d) { return tex!(\frac{1}{\} + d); }
double undeclared(double a) { return tex!(4q + a); }
#define ID(x) (x)
double wrapped(double d) { return ID(tex!(\sqrt{d} \times 2)); }
