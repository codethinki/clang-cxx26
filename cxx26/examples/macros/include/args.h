// args!: a command line written as tokens becomes a struct of the parsed
// values, a parse function and a usage text, built on Lyra.
//
//   #include <lyra/lyra.hpp>
//   #include <args.h>
//
//   args!(cli {
//     -v --verbose             "Print more output";
//     -n --count <N: int> = 3  "How many times";
//     --dry-run                "Do nothing";
//     <input: std::string>     "Input file";
//   });
//   cli::options o = cli::parse(argc, argv);  // o.verbose, o.count, o.dry_run, o.input
//   std::string usage = cli::help();
//
// An entry is `flags [<NAME: type>] [= default] "help";`:
//
//   -x            a short flag; --long-name a long flag (several of each are
//                 allowed, they are the same option)
//   <N: type>     the option takes a value of that type (N is the name Lyra
//                 shows for it in the usage text); without it the option is a
//                 switch, a bool that is false until the flag is given
//   = default     the member's initial value, C++ written after the type
//   <name: type>  alone, with no flags: a positional argument, a member named
//                 `name`
//
// For namespace `ns` the macro defines
//
//   struct options { ... };                      one member per entry
//   options parse(int argc, const char* const* argv);
//   std::string help();
//
// (and make_parser, which builds the Lyra parser both of them use). A member
// is named for the entry's first long flag, with each '-' of it written '_';
// for a positional argument, for its name. `parse` throws std::runtime_error,
// with Lyra's message, when Lyra reports an error (an unknown flag, a value
// that is not of the member's type). The member names in `options` are the
// user's own tokens where the name is one word (--count) and made names where
// it is dashed (--dry-run); the type and the default are the user's tokens
// too, so a mistake in either is a C++ error at it.
//
// Errors are reported at the user's tokens: a flag given twice (with a note at
// the first), a flag with no long name to name its member, a missing help
// string (with the fix that inserts one), a missing ':' or '>'. While the
// editor is completing nothing is reported, and the types being typed are
// offered by the compiler.
//
// This header does not include Lyra: the user includes <lyra/lyra.hpp> first.

#ifndef ARGS_H
#define ARGS_H

#include <meta>
#include <__meta/token_locations.h>

#include <cstddef>
#include <debugging>
#include <map>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "macro_kit.h"

namespace args_lib {

namespace mx = std::meta::__x;
using std::meta::token;
using std::meta::token_sequence;

// One flag of an entry: -v, --verbose, --dry-run.
struct flag_spec {
  token first{};        // the '-' or '--'
  token word{};         // the first word of the name (where errors point)
  token last{};         // the last word of the name
  std::string spelling; // "-v", "--dry-run"
  bool is_long = false;
  bool single_word = false;   // a long flag of one word: its token is the member's
};

// One entry of the block.
struct entry_spec {
  std::vector<flag_spec> flags;
  bool typed = false;
  token_sequence type;
  token hint{};             // the NAME of <NAME: type>
  std::string hint_spelling;
  bool has_default = false;
  token_sequence value;
  bool has_help = false;
  token help{};
  bool usable = false;      // enough was read to declare the member
  token member{};           // the declaring token, the user's own where it is one word
  std::string member_spelling;
  bool own_member = false;  // `member` is the user's token
};

class parser {
public:
  consteval explicit parser(token_sequence ts)
      : ts_(ts), t_(ts.begin(), ts.size()), n_(ts.size()), completing_(macro_kit::completing(ts)) {
    sp_ = new const char*[n_];
    ch_ = new char[n_];
    kd_ = new std::meta::token_kind[n_];
    gt_ = new unsigned char[n_]();
    gteq_ = new bool[n_]();
    // (Everything the parser compares often is classified once: the
    // evaluator charges a step for every character a comparison reads.)
    for (std::size_t i = 0; i < n_; ++i) {
      sp_[i] = std::meta::stringize(t_[i]);
      kd_[i] = std::meta::token_kind_of(t_[i]);
      const char* s = sp_[i];
      ch_[i] = s[0] != '\0' && s[1] == '\0' ? s[0] : '\0';
      if (s[0] == '-' && s[1] == '-' && s[2] == '\0')
        ch_[i] = dashes;
      if (s[0] == '>') {
        std::size_t n = 0;
        while (s[n] == '>')
          ++n;
        if (s[n] == '\0') {
          gt_[i] = static_cast<unsigned char>(n);
        } else if (s[n] == '=' && s[n + 1] == '\0') {
          gt_[i] = static_cast<unsigned char>(n);
          gteq_[i] = true;
        }
      }
    }
  }

  parser(const parser&) = delete;
  constexpr ~parser() {
    delete[] sp_;
    delete[] ch_;
    delete[] kd_;
    delete[] gt_;
    delete[] gteq_;
  }

  consteval bool failed() const { return failed_; }
  consteval bool completing() const { return completing_; }

  consteval void read() {
    if (n_ < 2 || kd_[0] != std::meta::token_kind::identifier || ch_[1] != '{') {
      error(t_[0], "args! expects a name and a braced list of options");
      return;
    }
    std::size_t close = 1;
    for (int depth = 0; close < n_; ++close) {
      if (opens(close))
        ++depth;
      else if (closes(close))
        --depth;
      if (depth == 0)
        break;
    }
    if (close + 1 < n_)
      error(t_[close + 1], "unexpected tokens after '}'");
    std::size_t begin = 2;
    int depth = 0;
    std::size_t count = 1;
    for (std::size_t i = 2; i < close && i < n_; ++i)
      if (ch_[i] == ';')
        ++count;
    entries_.reserve(count);
    for (std::size_t i = 2; i < close && i < n_; ++i) {
      if (opens(i))
        ++depth;
      else if (closes(i))
        --depth;
      else if (depth == 0 && ch_[i] == ';') {
        read_entry(begin, i, i);
        begin = i + 1;
      }
    }
    if (begin < close) // a last entry with no ';'
      read_entry(begin, close, close);
  }

  // What the macro expands to, after read() found the block valid (or, while
  // completing, for the entries it could read).
  consteval token_sequence expansion() const {
    const token ns = t_[0];
    token_sequence members;
    token_sequence adds;
    for (const entry_spec& e : entries_) {
      if (!e.usable)
        continue;
      const token use = std::meta::id(e.member_spelling);
      const token declared = e.own_member ? e.member : use;
      const token_sequence name = ^^{ \(declared) };
      const token_sequence type = e.type;
      const token_sequence value = e.value;
      if (!e.typed)
        members += ^^{ bool \(name) = false; };
      else if (e.has_default)
        members += ^^{ \(type) \(name) = \(value); };
      else
        members += ^^{ \(type) \(name){}; };
      token_sequence help = ^^{ "" };
      if (e.has_help)
        help = ^^{ \(e.help) };
      if (e.flags.empty()) {
        const token hint = std::meta::str_lit(e.hint_spelling);
        adds += ^^{ p |= lyra::arg(o.\(use), \(hint))(\(help)); };
        continue;
      }
      token_sequence names;
      for (const flag_spec& f : e.flags) {
        const token spelled = std::meta::str_lit(f.spelling);
        names += ^^{ [\(spelled)] };
      }
      if (!e.typed) {
        adds += ^^{ p |= lyra::opt(o.\(use))\(names)(\(help)); };
      } else {
        const token hint = std::meta::str_lit(e.hint_spelling);
        adds += ^^{ p |= lyra::opt(o.\(use), \(hint))\(names)(\(help)); };
      }
    }
    return ^^{
      namespace \(ns) {
        struct options {
          \(members)
        };
        inline lyra::cli make_parser([[maybe_unused]] options& o) {
          lyra::cli p;
          \(adds)
          return p;
        }
        inline options parse(int argc, const char* const* argv) {
          options o;
          auto result = make_parser(o).parse(lyra::args(argc, argv));
          if (!result)
            throw std::runtime_error(result.message());
          return o;
        }
        inline std::string help() {
          options o;
          std::ostringstream os;
          os << make_parser(o);
          return os.str();
        }
      }
    };
  }

private:
  consteval bool opens(std::size_t i) const { return ch_[i] == '{' || ch_[i] == '(' || ch_[i] == '['; }
  consteval bool closes(std::size_t i) const { return ch_[i] == '}' || ch_[i] == ')' || ch_[i] == ']'; }
  consteval bool is_string(std::size_t i) const {
    return kd_[i] == std::meta::token_kind::literal && sp_[i][0] == '"';
  }
  consteval bool is_name(std::size_t i) const {
    return kd_[i] == std::meta::token_kind::identifier || kd_[i] == std::meta::token_kind::keyword;
  }

  // Nothing is reported while completing: the input is not finished.
  consteval void error(token at, std::string_view message, mx::__diagnostic_fixit fix = {}) {
    failed_ = true;
    if (!completing_)
      (void)mx::__error(at, message, fix);
  }
  consteval void note(token at, std::string_view message) const {
    if (!completing_)
      (void)mx::__note(at, message);
  }

  // A word of a flag name: a name, or a number made of letters and digits
  // (the '2' of --level-2, the '8' of --utf-8).
  consteval bool is_word(std::size_t i) const {
    if (is_name(i))
      return true;
    if (kd_[i] != std::meta::token_kind::literal)
      return false;
    for (const char* p = sp_[i]; *p != '\0'; ++p)
      if (char c = *p; !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
        return false;
    return true;
  }

  // The name of a long flag at i, `word` or `word-word-...` written without
  // a space: the tokens up to end that it covers are [i, the result), and
  // `out` is its spelling.
  consteval std::size_t read_long_name(std::size_t i, std::size_t end, std::string& out) const {
    out = std::string(sp_[i]);
    std::size_t j = i + 1;
    while (j + 1 < end && ch_[j] == '-' && is_word(j + 1) && macro_kit::touching(t_[j - 1], t_[j]) &&
           macro_kit::touching(t_[j], t_[j + 1])) {
      out += '-';
      out += sp_[j + 1];
      j += 2;
    }
    return j;
  }

  // The tokens [begin, end) are one entry, ended by the token `semi`.
  consteval void read_entry(std::size_t begin, std::size_t end, std::size_t semi) {
    entry_spec e;
    if (begin == end) {
      error(t_[semi], "expected an option");
      return;
    }
    std::size_t i = begin;
    // The flags.
    while (i < end && (ch_[i] == '-' || ch_[i] == dashes)) {
      const bool is_long = ch_[i] == dashes;
      const std::string dash = is_long ? "--" : "-";
      if (i + 1 >= end || !is_name(i + 1) || !macro_kit::touching(t_[i], t_[i + 1])) {
        error(t_[i], "expected a flag name after '" + dash + "'");
        return;
      }
      flag_spec f;
      f.first = t_[i];
      f.word = t_[i + 1];
      f.is_long = is_long;
      std::string name;
      std::size_t next = i + 2;
      if (is_long) {
        next = read_long_name(i + 1, end, name);
      } else {
        name = std::string(sp_[i + 1]);
      }
      f.last = t_[next - 1];
      f.single_word = next == i + 2;
      f.spelling = dash + name;
      if (auto seen = declared_.find(f.spelling); seen != declared_.end()) {
        error(f.word, "duplicate flag '" + f.spelling + "'");
        note(seen->second, "first used here");
        dup_ = true;
      } else {
        declared_.emplace(f.spelling, f.word);
      }
      (void)mx::__role(f.first, f.last, mx::__semantic_token_kind::field, 0);
      e.flags.push_back(std::move(f));
      i = next;
    }

    // The value: <NAME: type>.
    std::size_t type_end = i; // the first token after the closing '>'
    bool equals_joined = false;
    if (i < end && ch_[i] == '<') {
      const std::size_t lt = i;
      ++i;
      if (i >= end || !is_name(i)) {
        error(t_[lt], "expected a name after '<'");
        return;
      }
      e.typed = true;
      e.hint = t_[i];
      e.hint_spelling = std::string(sp_[i]);
      ++i;
      if (i >= end || ch_[i] != ':') {
        error(e.hint, "expected ':' after the name", mx::__insert_after(e.hint, ":"));
        return;
      }
      ++i;
      // The type runs to the '>' that closes the '<': a nested '<' opens a
      // template argument list, and a joined '>>', '>=' or '>>=' is that many
      // closers (with an '=' after them for the last two).
      const std::size_t type_begin = i;
      std::size_t depth = 1;
      int nested = 0; // brackets and parentheses of the type itself
      std::size_t close = end;
      std::size_t extra = 0; // '>' of the closing token that belong to the type
      for (; i < end; ++i) {
        if (opens(i)) {
          ++nested;
        } else if (closes(i)) {
          --nested;
        } else if (nested == 0 && ch_[i] == '<') {
          ++depth;
        } else if (nested == 0 && gt_[i] != 0) {
          const std::size_t n = gt_[i];
          if (n < depth) {
            depth -= n;
          } else if (n == depth) {
            close = i;
            extra = n - 1;
            equals_joined = gteq_[i];
            break;
          } else {
            error(t_[i], "unbalanced '>' in the type");
            return;
          }
        }
      }
      const bool closed = close < end;
      if (!closed) {
        // No '>': the type runs to the end of the entry, less a last string
        // literal, which is then the help string.
        if (end - 1 > type_begin && is_string(end - 1))
          close = end - 1;
        error(t_[close - 1], "expected '>' to close the type", mx::__insert_after(t_[close - 1], ">"));
        if (!completing_)
          return;
      }
      e.type = ts_.subseq(type_begin, close - type_begin);
      for (std::size_t k = 0; k < extra; ++k)
        e.type += std::meta::tokenize(">");
      if (e.type.empty()) {
        error(closed ? t_[close] : t_[lt], "expected a type after ':'");
        if (!completing_)
          return;
      }
      type_end = closed ? close + 1 : close;
      i = type_end;
    }

    // The default and the help string.
    std::size_t value_begin = end;
    if (e.typed && equals_joined) {
      value_begin = type_end;
    } else if (i < end && ch_[i] == '=') {
      if (!e.typed) {
        error(t_[i], "a switch has no value to give a default");
        return;
      }
      value_begin = i + 1;
    }
    std::size_t help_at = end; // the help string's token, or end
    if (value_begin != end || (e.typed && equals_joined)) {
      // Everything up to a last string literal (after at least one token of
      // the value) is the default.
      const token eq = equals_joined ? t_[type_end - 1] : t_[value_begin - 1];
      if (value_begin >= end) {
        error(eq, "expected a value after '='");
        return;
      }
      std::size_t value_end = end;
      if (end - value_begin >= 2 && is_string(end - 1)) {
        help_at = end - 1;
        value_end = end - 1;
      }
      e.has_default = true;
      e.value = ts_.subseq(value_begin, value_end - value_begin);
    } else if (i < end) {
      if (is_string(i) && i + 1 == end) {
        help_at = i;
      } else {
        if (is_string(i))
          error(t_[i + 1], "unexpected tokens after the help string");
        else
          error(t_[i], "expected a help string");
        return;
      }
    }
    if (help_at < end) {
      e.has_help = true;
      e.help = t_[help_at];
    } else {
      error(t_[semi], "expected a help string", mx::__insert_after(t_[end - 1], " \"\""));
    }

    // The member.
    if (e.flags.empty()) {
      if (!e.typed) {
        error(t_[begin], "expected a flag or '<name: type>'");
        return;
      }
      e.member = e.hint;
      e.member_spelling = e.hint_spelling;
      e.own_member = true;
    } else {
      const flag_spec* name = nullptr;
      for (const flag_spec& f : e.flags)
        if (f.is_long) {
          name = &f;
          break;
        }
      if (name == nullptr) {
        error(e.flags[0].word, "flag '" + e.flags[0].spelling + "' needs a long name to name its member");
        return;
      }
      e.member_spelling = name->spelling.substr(2);
      for (char& c : e.member_spelling)
        if (c == '-')
          c = '_';
      e.own_member = name->single_word;
      e.member = name->word;
    }
    e.usable = !dup_;
    dup_ = false;
    entries_.push_back(std::move(e));
  }

  token_sequence ts_;
  std::span<const token> t_;
  std::size_t n_;
  bool completing_;
  static constexpr char dashes = 1; // ch_ of '--'
  const char** sp_ = nullptr; // the spelling of each token
  char* ch_ = nullptr;        // its character when it has one, `dashes` for '--', else 0
  std::meta::token_kind* kd_ = nullptr;
  unsigned char* gt_ = nullptr; // the '>' a token closes (>, >>, >=, >>=), else 0
  bool* gteq_ = nullptr;        // and it ends with '='.
  bool failed_ = false;
  bool dup_ = false;
  std::vector<entry_spec> entries_;
  std::map<std::string, token> declared_; // flag spelling -> its name token
};

} // namespace args_lib

// (A default argument: without one, args!() is refused before the macro
// runs, as "no matching function".)
__macro args(std::meta::token_sequence ts = ^^{}) {
  if (ts.empty()) {
    std::constexpr_error_str("args", "args! expects a name and a braced list of options");
    return ^^{};
  }
  args_lib::parser p(ts);
  p.read();
  if (p.failed() && !p.completing())
    return ^^{};
  return p.expansion();
}

#endif // ARGS_H
