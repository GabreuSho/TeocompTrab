#include "parser.hpp"
#include "../direcao.hpp"
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>

static char simbolo(const std::string &t) {
  if (t.size() != 1 || t[0] < '!' || t[0] > '~')
    throw std::runtime_error("simbolo invalido: '" + t + "'");
  return t[0] == '_' ? ' ' : t[0];
}

static int direcao(const std::string &t) {
  if (t.size() != 1)
    throw std::runtime_error("direcao invalida: '" + t + "' (use E, P ou D)");
  return Direcao::de(t[0]);
}

Descricao lerMaquina(std::istream &in) {
  Descricao d;
  std::set<std::tuple<int, char, char>> vistas;
  auto estado = [&](const std::string &nome) {
    for (std::size_t i = 0; i < d.estados.size(); ++i)
      if (d.estados[i] == nome)
        return (int)i;
    d.estados.push_back(nome);
    return (int)d.estados.size() - 1;
  };

  std::string linha;
  for (int n = 1; std::getline(in, linha); ++n) {
    std::istringstream ss(linha);
    std::vector<std::string> t;
    for (std::string p; ss >> p;)
      t.push_back(p);
    if (t.empty() || t[0].rfind("//", 0) == 0)
      continue;
    try {
      if (t[0] == "inicial:" || t[0] == "aceita:") {
        if (t.size() != 2)
          throw std::runtime_error("esperado um estado depois de " + t[0]);
        int &alvo = t[0] == "inicial:" ? d.inicial : d.aceita;
        if (alvo != -1)
          throw std::runtime_error(t[0] + " repetido");
        alvo = estado(t[1]);
        continue;
      }
      if (t.size() != 9 || t[3] != "->")
        throw std::runtime_error(
            "formato esperado: estado l1 l2 -> estado e1 e2 m1 m2");
      Regra r{};
      r.de = estado(t[0]);
      r.l1 = simbolo(t[1]);
      r.l2 = simbolo(t[2]);
      r.para = estado(t[4]);
      r.e1 = simbolo(t[5]);
      r.e2 = simbolo(t[6]);
      r.m1 = direcao(t[7]);
      r.m2 = direcao(t[8]);
      if (!vistas.insert({r.de, r.l1, r.l2}).second)
        throw std::runtime_error("transicao repetida (nao deterministica)");
      d.regras.push_back(r);
    } catch (const std::exception &e) {
      throw std::runtime_error("linha " + std::to_string(n) + ": " + e.what());
    }
  }
  if (d.inicial < 0 || d.aceita < 0)
    throw std::runtime_error("faltou 'inicial:' ou 'aceita:'");
  return d;
}

std::string validarEntrada(const std::string &w) {
  for (char c : w)
    if (c < '!' || c > '~' || c == '@' || c == '_')
      return "A entrada só pode ter ASCII visível, sem '@', '_' ou espaço.";
  return "";
}
