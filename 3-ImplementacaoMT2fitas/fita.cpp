#include "fita.hpp"
#include <string>
#include <vector>

Fita::Fita(Simbolo branco) : branco_(branco) {}

Fita::Simbolo Fita::read() const {
  return head_ < celulas_.size() ? celulas_[head_] : branco_;
}
void Fita::write(Simbolo s) {
  if (head_ >= celulas_.size())
    celulas_.resize(head_ + 1, branco_);
  celulas_[head_] = s;
}
void Fita::move(int d) {
  if (d < 0) {
    if (head_ == 0)
      return;
    --head_;
  } else if (d > 0) {
    ++head_;
  }
}

void Fita::reset(const std::string &input) {
  celulas_.assign(input.begin(), input.end());
  head_ = 0;
}

Fita::Posicao Fita::head() const { return head_; }
const std::vector<Fita::Simbolo> &Fita::cells() const { return celulas_; }
