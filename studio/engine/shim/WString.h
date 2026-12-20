// WString.h — Arduino's String for the page: what people's own screens (development/) use of it. Our code has none of it:
// on the board each one is a piece of the heap.
#pragma once
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

class String {
 public:
  String(const char *s = "") { put(s, s ? strlen(s) : 0); }
  String(const String &o) { put(o.p_, o.n_); }
  String(String &&o) : p_(o.p_), n_(o.n_) { o.p_ = nullptr, o.n_ = 0; }
  explicit String(char c) { put(&c, 1); }
  explicit String(int v, int base = 10) { num(v < 0 && base == 10, v < 0 && base == 10 ? 0ull - (long long)v : (unsigned)v, base); }
  explicit String(unsigned v, int base = 10) { num(false, v, base); }
  explicit String(long v, int base = 10) { num(v < 0 && base == 10, v < 0 && base == 10 ? 0ull - (long long)v : (unsigned long)v, base); }
  explicit String(unsigned long v, int base = 10) { num(false, v, base); }
  explicit String(long long v, int base = 10) { num(v < 0 && base == 10, v < 0 && base == 10 ? 0ull - (unsigned long long)v : (unsigned long long)v, base); }
  explicit String(unsigned long long v, int base = 10) { num(false, v, base); }
  explicit String(double v, int digits = 2) {
    char b[64];
    const int n = snprintf(b, sizeof b, "%.*f", digits, v);
    put(b, n < (int)sizeof b ? n : (int)sizeof b - 1);
  }
  explicit String(float v, int digits = 2) : String((double)v, digits) {}
  ~String() { free(p_); }

  String &operator=(const String &o) { return this == &o ? *this : (free(p_), p_ = nullptr, put(o.p_, o.n_), *this); }
  String &operator=(String &&o) {
    char *p = p_;
    const unsigned n = n_;
    return p_ = o.p_, n_ = o.n_, o.p_ = p, o.n_ = n, *this;
  }
  String &operator=(const char *s) { return *this = String(s); }

  const char *c_str() const { return p_ ? p_ : ""; }
  unsigned length() const { return n_; }
  bool isEmpty() const { return !n_; }
  bool reserve(unsigned) { return true; }
  char charAt(unsigned i) const { return i < n_ ? p_[i] : 0; }
  void setCharAt(unsigned i, char c) { if (i < n_) p_[i] = c; }
  char operator[](unsigned i) const { return charAt(i); }
  char &operator[](unsigned i) {
    static char none;
    return i < n_ ? p_[i] : (none = 0, none);
  }
  const char *begin() const { return c_str(); }
  const char *end() const { return c_str() + n_; }

  String &operator+=(const String &o) { return add(o.c_str(), o.n_); }
  String &operator+=(const char *s) { return s ? add(s, strlen(s)) : *this; }
  String &operator+=(char c) { return add(&c, 1); }
  template <class T> String &operator+=(T v) { return *this += String(v); }
  template <class T> bool concat(const T &v) { return *this += v, true; }
  template <class T> friend String operator+(String a, const T &v) { return a += v; }
  friend String operator+(const char *a, const String &b) { return String(a) += b; }

  bool equals(const String &o) const { return n_ == o.n_ && !memcmp(c_str(), o.c_str(), n_); }
  bool equalsIgnoreCase(const String &o) const { return !strcasecmp(c_str(), o.c_str()); }
  int compareTo(const String &o) const { return strcmp(c_str(), o.c_str()); }
  bool operator==(const String &o) const { return equals(o); }
  bool operator==(const char *s) const { return !strcmp(c_str(), s ? s : ""); }
  bool operator!=(const String &o) const { return !equals(o); }
  bool operator!=(const char *s) const { return !(*this == s); }
  bool operator<(const String &o) const { return compareTo(o) < 0; }
  bool operator>(const String &o) const { return compareTo(o) > 0; }

  bool startsWith(const String &s, unsigned from = 0) const { return from + s.n_ <= n_ && !memcmp(c_str() + from, s.c_str(), s.n_); }
  bool endsWith(const String &s) const { return s.n_ <= n_ && startsWith(s, n_ - s.n_); }
  int indexOf(char c, unsigned from = 0) const { return indexOf(String(c), from); }
  int indexOf(const String &s, unsigned from = 0) const {
    const char *at = from <= n_ ? strstr(c_str() + from, s.c_str()) : nullptr;
    return at ? (int)(at - c_str()) : -1;
  }
  int lastIndexOf(char c) const {
    const char *at = strrchr(c_str(), c);
    return at ? (int)(at - c_str()) : -1;
  }
  String substring(unsigned from, unsigned to = ~0u) const {
    if (from > to) { const unsigned t = from; from = to, to = t; }
    String out;
    if (from < n_) out.add(p_ + from, (to < n_ ? to : n_) - from);
    return out;
  }
  void replace(const String &what, const String &with) {
    String out;
    int from = 0;
    for (int at; what.n_ && (at = indexOf(what, from)) >= 0; from = at + what.n_) out.add(c_str() + from, at - from) += with;
    *this = out.add(c_str() + from, n_ - from);
  }
  void remove(unsigned from, unsigned n = ~0u) { *this = substring(0, from) + (n < n_ && from + n < n_ ? substring(from + n) : String()); }
  void trim() {
    unsigned a = 0, b = n_;
    while (a < b && isspace((unsigned char)p_[a])) a++;
    while (b > a && isspace((unsigned char)p_[b - 1])) b--;
    *this = substring(a, b);
  }
  void toUpperCase() { for (unsigned i = 0; i < n_; i++) p_[i] = toupper((unsigned char)p_[i]); }
  void toLowerCase() { for (unsigned i = 0; i < n_; i++) p_[i] = tolower((unsigned char)p_[i]); }
  void toCharArray(char *b, unsigned size, unsigned from = 0) const { if (size) snprintf(b, size, "%s", from < n_ ? p_ + from : ""); }
  long toInt() const { return atol(c_str()); }
  float toFloat() const { return atof(c_str()); }
  double toDouble() const { return atof(c_str()); }

 private:
  char *p_ = nullptr;
  unsigned n_ = 0;

  void put(const char *s, unsigned n) { n_ = 0, add(s, n); }
  String &add(const char *s, unsigned n) {
    char *p = n ? (char *)malloc(n_ + n + 1) : nullptr;  // (s may be a part of this very one)
    if (!p) return *this;
    if (n_) memcpy(p, p_, n_);
    memcpy(p + n_, s, n), p[n_ += n] = 0;
    return free(p_), p_ = p, *this;
  }
  void num(bool minus, unsigned long long v, int base) {
    char b[66], *p = b + sizeof b;
    do *--p = "0123456789abcdefghijklmnopqrstuvwxyz"[v % base]; while (v /= base);
    if (minus) *--p = '-';
    put(p, b + sizeof b - p);
  }
};
