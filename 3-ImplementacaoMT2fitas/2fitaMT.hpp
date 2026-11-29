#include "direcao.hpp"
#include "fita.hpp"
#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_map>

enum class Resultado { Aceita, Rejeita, Timeout };
class TwoTapeMT {
public:
  using Estado = int;
  using Simbolo = Fita::Simbolo;

  struct Transicao {
    Estado next;    // Proximo estado
    Simbolo w1, w2; // Simbolo de escrita
    int m1, m2;     // Esquerda = -1, parado = 0, direita = 1
  };

  TwoTapeMT(Simbolo branco, Estado start, Estado accept)
      : start_(start), accept_(accept), current_(start), f1_(branco),
        f2_(branco) {}

  void addTransition(Estado s, Simbolo a, Simbolo b, Transicao t) {
    auto ok = [](int d) {
      return d == Direcao::Esquerda || d == Direcao::Parado ||
             d == Direcao::Direita;
    };
    if (!ok(t.m1) || !ok(t.m2))
      throw std::invalid_argument("Movimento invalido!");
    delta_[{s, a, b}] = t;
  };

  void setInput(const std::string &input) {
    f1_.reset(std::string("@") + input);
    f2_.reset("");
    current_ = start_;
  }

  bool halted() const {
    if (current_ == accept_)
      return true;
    return delta_.find({current_, f1_.read(), f2_.read()}) == delta_.end();
  }

  bool accepted() const { return current_ == accept_; }

  void step() {
    auto it = delta_.find({current_, f1_.read(), f2_.read()});
    if (it == delta_.end())
      return;

    const auto &t = it->second;
    f1_.write(t.w1);
    f2_.write(t.w2);
    f1_.move(t.m1);
    f2_.move(t.m2);
    current_ = t.next;
  }

  // enum class Resultado { Aceita, Rejeita };

  Resultado run(std::size_t max_steps = 100'000'000) {
    while (--max_steps) {
      if (current_ == accept_)
        return Resultado::Aceita;
      auto it = delta_.find({current_, f1_.read(), f2_.read()});
      if (it == delta_.end())
        return Resultado::Rejeita;
      const auto &t = it->second;
      f1_.write(t.w1);
      f2_.write(t.w2);
      f1_.move(t.m1);
      f2_.move(t.m2);
      current_ = t.next;
    }
    return Resultado::Timeout;
  }

  Estado currentState() const { return current_; }
  const Fita &fita1() const { return f1_; }
  const Fita &fita2() const { return f2_; }

private:
  struct Key {
    Estado s;
    Simbolo a, b;
    bool operator==(const Key &) const = default;
  };
  struct KeyHash {
    std::size_t operator()(const Key &k) const {
      return std::hash<long long>{}((long long)k.s * 65536 +
                                    (unsigned char)k.a * 256 +
                                    (unsigned char)k.b);
    }
  };

  Estado start_, accept_, current_;
  Fita f1_, f2_;
  std::unordered_map<Key, Transicao, KeyHash> delta_;
};
