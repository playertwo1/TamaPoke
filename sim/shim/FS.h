// FS / File de Arduino sobre una carpeta del PC (la "tarjeta SD" del simulador).
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <memory>
#include <string>
#include <vector>
#include "Arduino.h"

#define FILE_READ "r"
#define FILE_WRITE "w"
#define FILE_APPEND "a"

namespace fs {

class File {
 public:
  File() {}
  explicit operator bool() const { return (bool)h_; }
  size_t read(uint8_t *buf, size_t n) { return h_ && h_->fp ? fread(buf, 1, n, h_->fp) : 0; }
  int read() { uint8_t c; return read(&c, 1) == 1 ? c : -1; }
  int peek() { if (!h_ || !h_->fp) return -1; int c = fgetc(h_->fp); if (c != EOF) ungetc(c, h_->fp); return c == EOF ? -1 : c; }
  size_t write(const uint8_t *buf, size_t n) { return h_ && h_->fp ? fwrite(buf, 1, n, h_->fp) : 0; }
  size_t write(uint8_t c) { return write(&c, 1); }
  size_t print(const char *s) { return write((const uint8_t *)s, strlen(s)); }
  size_t println(const char *s) { return print(s) + print("\n"); }
  void flush() { if (h_ && h_->fp) fflush(h_->fp); }
  size_t size() const { return h_ ? h_->size() : 0; }
  size_t position() const { return h_ && h_->fp ? (size_t)ftell(h_->fp) : 0; }
  int available() { return h_ && h_->fp ? (int)(size() - position()) : 0; }
  bool seek(uint32_t pos, int mode = SEEK_SET) { return h_ && h_->fp && fseek(h_->fp, (long)pos, mode) == 0; }
  void close() { h_.reset(); }
  bool isDirectory() const { return h_ && h_->dir; }
  const char *name() const { return h_ ? h_->base.c_str() : ""; }
  const char *path() const { return h_ ? h_->vpath.c_str() : ""; }
  File openNextFile();
  void rewindDirectory() { if (h_) h_->next = 0; }
  void setTimeout(uint32_t) {}
 private:
  friend class FS;
  struct H {
    FILE *fp = nullptr;
    bool dir = false;
    std::string real, vpath, base;
    std::vector<std::string> names;
    size_t next = 0;
    ~H() { if (fp) fclose(fp); }
    size_t size() const;
  };
  std::shared_ptr<H> h_;
};

class FS {
 public:
  File open(const char *path, const char *mode = FILE_READ, bool create = false);
  File open(const String &p, const char *mode = FILE_READ, bool create = false) { return open(p.c_str(), mode, create); }
  bool exists(const char *path);
  bool exists(const String &p) { return exists(p.c_str()); }
  bool remove(const char *path);
  bool remove(const String &p) { return remove(p.c_str()); }
  bool rename(const char *a, const char *b);
  bool rename(const String &a, const String &b) { return rename(a.c_str(), b.c_str()); }
  bool mkdir(const char *path);
  bool mkdir(const String &p) { return mkdir(p.c_str()); }
  bool rmdir(const char *path);
 protected:
  // lectura: lo escrito (wroot) tapa lo de la SD de verdad (root, solo lectura); escritura: siempre wroot
  std::string real(const char *p, bool write = false) const;
  std::string under(const std::string &base, const char *p) const;
  virtual const std::string &root() const = 0;
  virtual const std::string &wroot() const = 0;
};
}  // namespace fs

using fs::File;
using fs::FS;
