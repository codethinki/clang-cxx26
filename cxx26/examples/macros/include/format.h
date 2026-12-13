// format! and println!: a format string whose braces name values.
//
//   std::string name = "Ann"; double total = 12.5; int count = 3;
//   format!("Hello {name}, you owe {total:.2f} ({count} items)")
//   format!("{0} + {0} = {1}", x, 2 * x)          // positional, by index
//   format!("{n} new {kind}", n = 5, kind = k)    // named arguments
//   println!("{u.name} has {count} items")        // a member path
//
// The input is a narrow string literal (a raw one too), then arguments
// separated by commas: an expression, or `name = expression`. Placeholders:
//   {}  {N}  {name}  {a.b.c}   each with an optional :spec (std::format's;
//   a nested {} in a spec names its argument the same way); {{ and }} are
//   braces. A name that is not a named argument is a capture: the variable
//   of that name (or the member path) at the invocation.
//
// The expansion is one call, `::std::format("<rewritten>", (arg0), ...)`
// (`::std::println` for println!), with every placeholder rewritten to
// {index[:spec]}. The arguments are numbered positional first, then named,
// then captures (each distinct capture once), so every expression, and every
// capture, appears once in the call and is evaluated once, whatever the
// number of placeholders. A named argument wins over a capture of the same
// name. A user expression is spliced in parentheses.
//
// Errors are located at the string literal (the compiler gives no position
// inside one); an unused argument is a warning at the argument, with a fix-it
// removing it.

#ifndef FORMAT_H
#define FORMAT_H

#include <meta>
#include <__meta/token_locations.h>

#include <cstddef>
#include <cstdint>
#include <debugging>
#include <format>
#include <map>
#include <optional>
#include <span>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include "macro_kit.h"

namespace format_lib {
namespace detail {

namespace mx = std::meta::__x;
using std::meta::token;
using std::meta::token_sequence;

// Tokens [first, last] of the invocation, and for a named argument the token
// where its expression starts.
struct argument {
  std::size_t first;      // the first token of the argument (the name, if named)
  std::size_t last;       // the last token
  std::size_t expression; // the first token of the expression
  bool named;
  bool used = false;
};

consteval bool is_digit(char c) { return c >= '0' && c <= '9'; }
consteval bool is_name_start(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
consteval bool is_name_char(char c) { return is_name_start(c) || is_digit(c); }

// A name, or names joined by '.': a variable or a member path.
consteval bool is_path(std::string_view text) {
  bool start = true;
  for (char c : text) {
    if (start ? !is_name_start(c) : !(is_name_char(c) || c == '.'))
      return false;
    start = c == '.';
  }
  return !start;
}

// The rewritten format string, written into a buffer of known size: the
// evaluator pays for every std::string append, and only a few cost much less
// per character.
class text_buffer {
public:
  consteval explicit text_buffer(std::size_t capacity) : data_(capacity), size_(0) {}
  consteval void append(std::string_view text) {
    __builtin_memcpy(data_.data() + size_, text.data(), text.size());
    size_ += text.size();
  }
  consteval void push(char c) { data_[size_++] = c; }
  consteval void number(std::size_t n) {
    char digits[20];
    std::size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + n % 10);
      n /= 10;
    } while (n != 0);
    while (count != 0)
      push(digits[--count]);
  }
  consteval std::string str() const { return std::string(data_.data(), size_); }

private:
  std::vector<char> data_;
  std::size_t size_;
};

// The parse of one invocation, which also writes the code it expands to.
// Each function reports its own errors and goes on, so that every error is
// reported at once; `failed()` says whether any was. While the editor is
// completing nothing is reported, and the arguments are still injected, so
// that C++ completion works inside them.
//
// The format string is rewritten by appending runs of it (not character by
// character): the evaluator pays for every std::string operation.
class parser {
public:
  consteval explicit parser(token_sequence ts)
      : ts_(ts), t_(ts.begin(), ts.size()), n_(ts.size()), completing_(macro_kit::completing(ts)) {}

  consteval void parse() {
    if (!read_arguments())
      return;
    rewrite(*format_);
    report_unmatched();
    if (!failed_) // (the arguments' use is known only for a string that is right)
      report_unused();
  }

  consteval bool failed() const { return failed_; }
  consteval bool completing() const { return completing_; }

  // The call's arguments: ", (a), (b), ...", positional then named then
  // captures.
  consteval token_sequence call_arguments() const {
    token_sequence out;
    for (const argument& a : positional_)
      out += argument_tokens(a);
    for (const argument& a : named_)
      out += argument_tokens(a);
    for (const token_sequence& c : captures_)
      out += ^^{ , (\(c)) };
    return out;
  }

  // The format string literal.
  consteval token_sequence format_literal() const {
    return std::meta::tokenize(requote_ ? macro_kit::quote(rewritten_.str()) : prefix_ + rewritten_.str() + suffix_);
  }

  // All the arguments as the user wrote them, with an empty format string:
  // what is injected while completing an unfinished input, so that C++
  // completion still works in them.
  consteval token_sequence unchecked_arguments() const {
    token_sequence out;
    for (const argument& a : positional_)
      out += argument_tokens(a);
    for (const argument& a : named_)
      out += argument_tokens(a);
    return out;
  }

private:
  token_sequence ts_;
  std::span<const token> t_;
  std::size_t n_;
  bool completing_;
  bool failed_ = false;
  // The format string: its text (as written, when it has no escapes, and
  // then spelled again between prefix_ and suffix_; else its decoded value,
  // quoted again when the string is made).
  std::optional<std::string> format_;
  std::string prefix_ = "\"";
  std::string suffix_ = "\"";
  bool requote_ = false;
  std::vector<argument> positional_;
  std::vector<argument> named_;
  std::map<std::string_view, std::size_t> named_by_name_; // into named_
  std::vector<token_sequence> captures_;
  std::map<std::uint64_t, std::size_t> capture_by_hash_; // into captures_
  std::vector<std::string_view> capture_paths_; // views into the format string
  text_buffer rewritten_{0};
  std::size_t next_automatic_ = 0;
  std::vector<std::size_t> unmatched_; // offsets in the value of the braces without a partner
  std::vector<bool> unmatched_open_;   // true for '{', false for '}'

  // ---------------------------------------------------------- diagnostics ----

  consteval void report_error(token at, std::string message, mx::__diagnostic_fixit fix = {}) {
    failed_ = true;
    if (!completing_)
      (void)mx::__error(at, message, fix);
  }

  consteval void report_string_error(std::string message) { report_error(t_[0], message); }

  // ---------------------------------------------------------------- input ----

  consteval token_sequence argument_tokens(const argument& a) const {
    const token_sequence expression = ts_.subseq(a.expression, a.last + 1 - a.expression);
    return ^^{ , (\(expression)) };
  }

  // Splits the input at its top-level commas: the string first, then the
  // arguments. False when there is no format string.
  consteval bool read_arguments() {
    std::size_t depth = 0;
    std::size_t start = 0;
    std::vector<std::size_t> commas;
    for (std::size_t i = 0; i < n_; ++i) {
      const std::string_view text = std::meta::stringize(t_[i]);
      const char c = text.size() == 1 ? text[0] : '\0';
      if (c == '(' || c == '[' || c == '{')
        ++depth;
      else if (c == ')' || c == ']' || c == '}')
        --depth;
      else if (c == ',' && depth == 0)
        commas.push_back(i);
    }
    const std::size_t first_end = commas.empty() ? n_ : commas[0];
    if (first_end != 1 || !read_format_string()) {
      report_error(t_[0], "format! expects a string literal first");
      return false;
    }
    for (std::size_t k = 0; k < commas.size(); ++k) {
      start = commas[k] + 1;
      const std::size_t end = k + 1 < commas.size() ? commas[k + 1] : n_;
      if (start == end) {
        if (k + 1 < commas.size())
          report_error(t_[commas[k + 1]], "expected an argument before ','");
        continue; // a trailing comma
      }
      read_argument(start, end);
    }
    return true;
  }

  // Reads the format string at token 0: a plain or raw narrow literal. The
  // text is taken from the spelling when it has no escapes (the evaluator
  // pays for every character decoded or quoted).
  consteval bool read_format_string() {
    const std::string_view spelled = std::meta::stringize(t_[0]);
    if (spelled.size() >= 2 && spelled[0] == '"' && spelled.find('\\') == std::string_view::npos) {
      format_ = std::string(spelled.substr(1, spelled.size() - 2));
      return true;
    }
    format_ = macro_kit::string_value(t_[0]);
    if (!format_)
      return false;
    if (spelled[0] == 'R') {
      const std::size_t open = spelled.find('(');
      prefix_ = std::string(spelled.substr(0, open + 1));
      suffix_ = ")" + std::string(spelled.substr(2, open - 2)) + "\"";
    } else {
      requote_ = true;
    }
    return true;
  }

  consteval void read_argument(std::size_t start, std::size_t end) {
    const bool named = end - start >= 2 && macro_kit::is_name(t_[start]) &&
                       std::meta::token_kind_of(t_[start]) == std::meta::token_kind::identifier &&
                       std::string_view(std::meta::stringize(t_[start + 1])) == "=";
    if (!named) {
      positional_.push_back({start, end - 1, start, false});
      return;
    }
    (void)mx::__role(t_[start], mx::__semantic_token_kind::parameter,
                     static_cast<unsigned>(mx::__semantic_token_modifier::declaration));
    if (end - start == 2) {
      report_error(t_[start + 1], "expected an expression after '='");
      return;
    }
    const std::string_view name = std::meta::stringize(t_[start]);
    if (auto same = named_by_name_.find(name); same != named_by_name_.end()) {
      report_error(t_[start], "named argument '" + std::string(name) + "' is given twice");
      return;
    }
    named_by_name_.emplace(name, named_.size());
    named_.push_back({start, end - 1, start + 2, true});
  }

  // ------------------------------------------------------------- rewriting ----

  // Appends the index of the argument an id names, after marking it used.
  // An id is empty (the next positional), digits (that positional) or a name
  // or member path (a named argument, else a capture). After an error, 0.
  consteval void resolve(std::string_view id) {
    const std::size_t positional = positional_.size();
    if (id.empty() || is_digit(id[0])) {
      std::size_t index = next_automatic_;
      bool numeric = id.empty();
      if (!numeric) {
        numeric = true;
        index = 0;
        for (char c : id) {
          if (!is_digit(c) || index > 100000000) {
            numeric = false;
            break;
          }
          index = index * 10 + (c - '0');
        }
      } else {
        ++next_automatic_;
      }
      if (!numeric) {
        report_string_error("invalid argument name '" + std::string(id) + "' in format string");
        rewritten_.push('0');
        return;
      }
      if (index >= positional) {
        report_string_error("positional argument {" + std::to_string(index) + "} is out of range (" +
                            std::to_string(positional) + " arguments given)");
        rewritten_.push('0');
        return;
      }
      positional_[index].used = true;
      rewritten_.number(index);
      return;
    }
    if (!is_path(id)) {
      report_string_error("invalid argument name '" + std::string(id) + "' in format string");
      rewritten_.push('0');
      return;
    }
    const std::size_t dot = id.find('.');
    const std::string_view root = id.substr(0, dot);
    if (auto it = named_by_name_.find(root); it != named_by_name_.end()) {
      if (dot != std::string_view::npos) {
        report_string_error("'" + std::string(id) + "' selects a member of the named argument '" + std::string(root) +
                            "'; write the member in the argument");
        rewritten_.push('0');
        return;
      }
      named_[it->second].used = true;
      rewritten_.number(positional + it->second);
      return;
    }
    rewritten_.number(positional + named_.size() + capture(id));
  }

  // The index among the captures of the one for id, added if new. The
  // captures are found by a hash of their text (the evaluator pays for every
  // string comparison); the text is compared only when a hash is found.
  consteval std::size_t capture(std::string_view id) {
    std::uint64_t h = 14695981039346656037ull;
    for (char c : id)
      h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    for (;; ++h) {
      auto it = capture_by_hash_.find(h);
      if (it == capture_by_hash_.end())
        break;
      if (capture_paths_[it->second] == id)
        return it->second;
    }
    capture_by_hash_.emplace(h, captures_.size());
    capture_paths_.push_back(id);
    captures_.push_back(std::meta::tokenize(id));
    return captures_.size() - 1;
  }

  // The replacement field that starts at v[open] == '{'; returns the offset
  // after it. A '{' with no closing '}' is unmatched (everything after it is
  // taken as its field).
  consteval std::size_t field(std::string_view v, std::size_t open) {
    const std::size_t n = v.size();
    std::size_t k = open + 1;
    while (k < n && v[k] != ':' && v[k] != '}')
      ++k;
    if (k >= n) {
      unmatched(open, true);
      return n;
    }
    rewritten_.push('{');
    resolve(v.substr(open + 1, k - open - 1));
    std::size_t m = k;
    if (v[k] == ':') {
      // The spec, up to the '}' that closes the field; a nested {id} in it is
      // an argument too.
      std::size_t run = k; // the start of the text not yet appended
      m = k + 1;
      while (m < n && v[m] != '}') {
        if (v[m] != '{') {
          ++m;
          continue;
        }
        const std::size_t close = v.find('}', m + 1);
        if (close == std::string_view::npos) {
          unmatched(m, true);
          return n;
        }
        rewritten_.append(v.substr(run, m + 1 - run));
        resolve(v.substr(m + 1, close - m - 1));
        run = close;
        m = close + 1;
      }
      if (m >= n) {
        unmatched(open, true);
        return n;
      }
      rewritten_.append(v.substr(run, m - run));
    }
    rewritten_.push('}');
    return m + 1;
  }

  consteval void unmatched(std::size_t at, bool open) {
    unmatched_.push_back(at);
    unmatched_open_.push_back(open);
  }

  consteval void rewrite(const std::string& value) {
    const std::string_view v = value;
    const std::size_t n = v.size();
    // Each "{}" becomes at most "{" + 9 digits + "}": 6 times its size covers
    // any string.
    rewritten_ = text_buffer(6 * n + 64);
    std::size_t i = 0;
    while (i < n) {
      std::size_t run = i;
      while (i < n && v[i] != '{' && v[i] != '}')
        ++i;
      rewritten_.append(v.substr(run, i - run));
      if (i >= n)
        break;
      if (i + 1 < n && v[i + 1] == v[i]) {
        rewritten_.append(v.substr(i, 2));
        i += 2;
      } else if (v[i] == '{') {
        i = field(v, i);
      } else {
        unmatched(i, false);
        ++i;
      }
    }
  }

  // The unmatched braces, reported once at the string, with one fix-it that
  // doubles them all (the first error carries it). The replacement is built
  // from the literal's spelling, so a raw string stays raw; a string with
  // escapes is spelled again from its value.
  consteval void report_unmatched() {
    if (unmatched_.empty())
      return;
    std::string text = *format_;
    for (std::size_t k = unmatched_.size(); k-- > 0;)
      text.insert(unmatched_[k], 1, text[unmatched_[k]]);
    const std::string fixed = requote_ ? macro_kit::quote(text) : prefix_ + text + suffix_;
    const std::string_view replacement = std::define_static_string(fixed);
    for (std::size_t k = 0; k < unmatched_.size(); ++k) {
      mx::__diagnostic_fixit fix = k == 0 ? mx::__replace(t_[0], t_[0], replacement) : mx::__diagnostic_fixit{};
      report_error(t_[0], unmatched_open_[k] ? "unmatched '{' in format string" : "unmatched '}' in format string", fix);
    }
  }

  // An argument no placeholder uses is a warning, with a fix-it that removes
  // it with the comma before it.
  consteval void report_unused() {
    if (completing_)
      return;
    for (const argument& a : positional_)
      if (!a.used)
        (void)mx::__warning(t_[a.first], "positional argument is never used", mx::__remove(t_[a.first - 1], t_[a.last]));
    for (const argument& a : named_)
      if (!a.used)
        (void)mx::__warning(t_[a.first], "named argument '" + std::string(std::meta::stringize(t_[a.first])) +
                                             "' is never used",
                            mx::__remove(t_[a.first - 1], t_[a.last]));
  }
};

// What either macro calls its function with: the format string literal and
// the arguments (", (a), (b)"), or nothing when the input is wrong.
struct expansion {
  token_sequence format;
  token_sequence arguments;
  bool ok;
};

consteval expansion expand(token_sequence ts) {
  parser parse(ts);
  parse.parse();
  if (parse.completing() && parse.failed())
    return {^^{ "" }, parse.unchecked_arguments(), true};
  if (parse.failed())
    return {{}, {}, false};
  return {parse.format_literal(), parse.call_arguments(), true};
}

} // namespace detail
} // namespace format_lib

// (Default arguments: without one, format!() is refused before the macro
// runs, as "no matching function".)
__macro format(std::meta::token_sequence ts = ^^{}) {
  if (ts.empty()) {
    std::constexpr_error_str("format", "format! expects a format string");
    return ^^{ ::std::string{} };
  }
  const format_lib::detail::expansion e = format_lib::detail::expand(ts);
  if (!e.ok)
    return ^^{ ::std::string{} };
  const std::meta::token_sequence format = e.format;
  const std::meta::token_sequence arguments = e.arguments;
  return ^^{ ::std::format(\(format) \(arguments)) };
}

__macro println(std::meta::token_sequence ts = ^^{}) {
  if (ts.empty()) {
    std::constexpr_error_str("println", "println! expects a format string");
    return ^^{ ((void)0) };
  }
  const format_lib::detail::expansion e = format_lib::detail::expand(ts);
  if (!e.ok)
    return ^^{ ((void)0) };
  const std::meta::token_sequence format = e.format;
  const std::meta::token_sequence arguments = e.arguments;
  return ^^{ ::std::println(\(format) \(arguments)) };
}

#endif // FORMAT_H
