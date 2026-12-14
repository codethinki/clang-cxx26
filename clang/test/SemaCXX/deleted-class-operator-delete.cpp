// RUN: %clang_cc1 -std=c++17 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-pc-windows-msvc -fsyntax-only -verify %s

// A class allocation or deallocation function is odr-used by the definition
// of a constructor or destructor ([basic.def.odr]), but these definitions do
// not designate a deleted one ([dcl.fct.def.delete]p2). The idiom below (from
// llvm/Support/YAMLParser.h) only forbids delete-expressions.

namespace std { using size_t = decltype(sizeof(0)); }
struct Alloc {};

struct Node {
  Node(int);
  void *operator new(std::size_t, Alloc &) noexcept;
  void operator delete(void *, Alloc &) noexcept;
  void operator delete(void *) noexcept = delete; // expected-note {{explicitly marked deleted}}
protected:
  ~Node() = default;
};

struct Leaf final : Node {
  Leaf() : Node(0) {}
  ~Leaf() {}
};

struct Self {
  void operator delete(void *) = delete;
  Self() {}
  ~Self() {}
};

template <class T> struct Tmpl {
  void operator delete(void *, std::size_t) = delete;
  Tmpl() {}
};
Tmpl<int> TI;

void use(Alloc &A, Leaf *L) {
  new (A) Leaf();
  delete L; // expected-error {{attempt to use a deleted function}}
}
