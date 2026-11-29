#pragma once
#include <istream>
#include <string>
#include <vector>

// Descricao de uma MT de 2 fitas lida de um arquivo .mt2 (ver LEIAME.md).
// So dados: quem simula e a TwoTapeMT.
struct Regra {
  int de;
  char l1, l2;
  int para;
  char e1, e2;
  int m1, m2; // valores de Direcao
};

struct Descricao {
  std::vector<std::string> estados; // indice = numero do estado
  int inicial = -1, aceita = -1;
  std::vector<Regra> regras;
};

// Lanca std::runtime_error com o numero da linha se o arquivo for invalido.
Descricao lerMaquina(std::istream &in);

// Devolve "" se a entrada e valida, senao a mensagem de erro.
std::string validarEntrada(const std::string &w);
