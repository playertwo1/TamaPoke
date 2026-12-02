// Imitacion de String de Arduino sobre std::string (solo lo que usa el juego).
#pragma once
#include <string>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

class __FlashStringHelper;

class String {
 public:
  String() {}
  String(const char *s) : s_(s ? s : "") {}
  String(const String &o) = default;
  String(String &&o) = default;
  String &operator=(const String &o) = default;
  String &operator=(String &&o) = default;
  String &operator=(const char *s) { s_ = s ? s : ""; return *this; }
  explicit String(char c) : s_(1, c) {}
  explicit String(int v, unsigned base = 10) { num(v, base); }
  explicit String(unsigned v, unsigned base = 10) { unum(v, base); }
  explicit String(long v, unsigned base = 10) { num(v, base); }
  explicit String(unsigned long v, unsigned base = 10) { unum(v, base); }
  explicit String(long long v, unsigned base = 10) { num(v, base); }
  explicit String(unsigned long long v, unsigned base = 10) { unum(v, base); }
  explicit String(float v, unsigned dec = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", (int)dec, (double)v); s_ = b; }
  explicit String(double v, unsigned dec = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", (int)dec, v); s_ = b; }

  size_t length() const { return s_.size(); }
  const char *c_str() const { return s_.c_str(); }
  bool isEmpty() const { return s_.empty(); }
  char operator[](size_t i) const { return i < s_.size() ? s_[i] : 0; }
  char charAt(size_t i) const { return (*this)[i]; }
  explicit operator bool() const { return !s_.empty(); }

  String &operator+=(const String &o) { s_ += o.s_; return *this; }
  String &operator+=(const char *o) { if (o) s_ += o; return *this; }
  String &operator+=(char c) { s_ += c; return *this; }
  String &operator+=(int v) { s_ += String(v).s_; return *this; }
  String &operator+=(unsigned v) { s_ += String(v).s_; return *this; }
  String &operator+=(long v) { s_ += String(v).s_; return *this; }
  String &operator+=(unsigned long v) { s_ += String(v).s_; return *this; }
  bool concat(const char *o) { *this += o; return true; }
  bool concat(char c) { s_ += c; return true; }
  bool concat(const String &o) { s_ += o.s_; return true; }
  friend String operator+(const String &a, const String &b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, const char *b) { String r(a); r += b; return r; }
  friend String operator+(const char *a, const String &b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, char b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, int b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, unsigned b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, long b) { String r(a); r += b; return r; }
  friend String operator+(const String &a, unsigned long b) { String r(a); r += b; return r; }

  bool operator==(const String &o) const { return s_ == o.s_; }
  bool operator==(const char *o) const { return s_ == (o ? o : ""); }
  bool operator!=(const String &o) const { return s_ != o.s_; }
  bool operator!=(const char *o) const { return !(*this == o); }
  bool operator<(const String &o) const { return s_ < o.s_; }
  bool equals(const char *o) const { return *this == o; }
  bool equals(const String &o) const { return *this == o; }
  bool equalsIgnoreCase(const String &o) const {
    if (s_.size() != o.s_.size()) return false;
    for (size_t i = 0; i < s_.size(); i++) if (tolower((unsigned char)s_[i]) != tolower((unsigned char)o.s_[i])) return false;
    return true;
  }
  int compareTo(const String &o) const { return s_.compare(o.s_); }

  bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0 && s_.size() >= p.s_.size(); }
  bool startsWith(const String &p, size_t off) const { return off <= s_.size() && s_.compare(off, p.s_.size(), p.s_) == 0 && s_.size() - off >= p.s_.size(); }
  bool endsWith(const String &p) const { return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0; }
  int indexOf(char c, size_t from = 0) const { size_t r = s_.find(c, from); return r == std::string::npos ? -1 : (int)r; }
  int indexOf(const String &t, size_t from = 0) const { size_t r = s_.find(t.s_, from); return r == std::string::npos ? -1 : (int)r; }
  int lastIndexOf(char c) const { size_t r = s_.rfind(c); return r == std::string::npos ? -1 : (int)r; }
  int lastIndexOf(const String &t) const { size_t r = s_.rfind(t.s_); return r == std::string::npos ? -1 : (int)r; }
  String substring(size_t from) const { return from >= s_.size() ? String() : String(s_.substr(from).c_str()); }
  String substring(size_t from, size_t to) const {
    if (to > s_.size()) to = s_.size();
    if (from >= to) return String();
    return String(s_.substr(from, to - from).c_str());
  }
  void trim() {
    size_t a = 0, b = s_.size();
    while (a < b && isspace((unsigned char)s_[a])) a++;
    while (b > a && isspace((unsigned char)s_[b - 1])) b--;
    s_ = s_.substr(a, b - a);
  }
  void toUpperCase() { for (auto &c : s_) c = (char)toupper((unsigned char)c); }
  void toLowerCase() { for (auto &c : s_) c = (char)tolower((unsigned char)c); }
  void replace(const String &a, const String &b) {
    if (a.s_.empty()) return;
    size_t p = 0;
    while ((p = s_.find(a.s_, p)) != std::string::npos) { s_.replace(p, a.s_.size(), b.s_); p += b.s_.size(); }
  }
  void remove(size_t idx, size_t cnt = (size_t)-1) { if (idx < s_.size()) s_.erase(idx, cnt); }
  long toInt() const { return strtol(s_.c_str(), nullptr, 10); }
  float toFloat() const { return (float)strtod(s_.c_str(), nullptr); }
  double toDouble() const { return strtod(s_.c_str(), nullptr); }
  void reserve(size_t n) { s_.reserve(n); }
  void clear() { s_.clear(); }
  void getBytes(unsigned char *buf, size_t n, size_t idx = 0) const {
    if (!n) return;
    size_t k = idx < s_.size() ? s_.size() - idx : 0;
    if (k > n - 1) k = n - 1;
    memcpy(buf, s_.c_str() + idx, k);
    buf[k] = 0;
  }
  void toCharArray(char *buf, size_t n, size_t idx = 0) const { getBytes((unsigned char *)buf, n, idx); }

 private:
  template <class T> void num(T v, unsigned base) {
    char b[70]; int n = 0; bool neg = v < 0; unsigned long long u = neg ? (unsigned long long)(-(long long)v) : (unsigned long long)v;
    do { unsigned d = (unsigned)(u % base); b[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); u /= base; } while (u);
    if (neg) b[n++] = '-';
    s_.clear();
    while (n) s_ += b[--n];
  }
  template <class T> void unum(T v, unsigned base) {
    char b[70]; int n = 0; unsigned long long u = v;
    do { unsigned d = (unsigned)(u % base); b[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); u /= base; } while (u);
    s_.clear();
    while (n) s_ += b[--n];
  }
  std::string s_;
};
