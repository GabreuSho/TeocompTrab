#pragma once
#include <stdexcept>
#include <string>

namespace Direcao {
constexpr int Esquerda = -1;
constexpr int Parado = 0;
constexpr int Direita = 1;

inline int de(char c) {
  switch (c) {
  case 'E':
    return Esquerda;
  case 'P':
    return Parado;
  case 'D':
    return Direita;
  default:
    throw std::invalid_argument(std::string("Direcao invalida: '") + c + "'!");
  }
}

} // namespace Direcao
