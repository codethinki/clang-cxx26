// Declarations only: enough of Lyra's interface for args.h's expansion to
// type-check under -fsyntax-only. Nothing here is defined.
#ifndef LYRA_STUB_H
#define LYRA_STUB_H

#include <iosfwd>
#include <string>

namespace lyra {

struct parse_result {
  explicit operator bool() const;
  std::string message() const;
};

struct args {
  args(int argc, const char* const* argv);
};

class opt {
public:
  explicit opt(bool& flag);
  template <class T> opt(T& value, const std::string& hint);
  opt& operator[](const std::string& name);
  opt& operator()(const std::string& help);
};

class arg {
public:
  template <class T> arg(T& value, const std::string& hint);
  arg& operator()(const std::string& help);
};

class cli {
public:
  cli& operator|=(const opt&);
  cli& operator|=(const arg&);
  parse_result parse(const args&) const;
};

template <class Stream> Stream& operator<<(Stream& os, const cli&);

} // namespace lyra

#endif
