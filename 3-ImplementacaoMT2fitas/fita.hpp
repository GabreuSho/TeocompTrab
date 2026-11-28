#pragma once
#include <string>
#include <vector>

class Fita {
public:
  using Simbolo = char;
  using Posicao = std::size_t;

  explicit Fita(Simbolo branco = ' ');

  Simbolo read() const;
  void write(Simbolo s);
  void move(int d);
  void reset(const std::string &input);

  Posicao head() const;
  const std::vector<Simbolo> &cells() const;

private:
  std::vector<Simbolo> celulas_;
  Posicao head_ = 0;
  Simbolo branco_;
};
