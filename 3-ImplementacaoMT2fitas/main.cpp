#include "2fitaMT.hpp"
#include <iostream>
#include <string>

static int passed = 0;
static int failed = 0;

static void expect(bool esperado, bool obtido, const std::string &desc) {
  if (esperado == obtido) {
    std::cout << "    [ok]   " << desc << "\n";
    ++passed;
  } else {
    std::cout << "    [FAIL] " << desc << "  (esperado=" << esperado
              << ", obtido=" << obtido << ")\n";
    ++failed;
  }
}

static std::string tape2String(const Fita &f) {
  std::string s(f.cells().begin(), f.cells().end());
  while (!s.empty() && s.back() == ' ')
    s.pop_back();
  return s;
}

// ------------------------------------------------------------
// Teste 0: sanidade — '@' não pode comer o 1º caractere
// ------------------------------------------------------------
static void teste0() {
  std::cout << "\n== Teste 0: setInput preserva a entrada ==\n";
  TwoTapeMT mt(' ', 0, 1);
  mt.setInput("abc");
  std::string got(mt.fita1().cells().begin(), mt.fita1().cells().end());
  expect("abc" == got.substr(1), true,
         std::string("fita1 comeca com '@abc' (obtido=\"") + got + "\")");
}

// ------------------------------------------------------------
// Teste 1: aceita se o 1º simbolo da entrada é '1'
// ------------------------------------------------------------
static void teste1() {
  std::cout << "\n== Teste 1: aceita se comeca com '1' ==\n";
  TwoTapeMT mt(' ', 0, 1);
  mt.addTransition(0, '@', ' ',
                   {0, '@', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(0, '1', ' ',
                   {1, '1', ' ', Direcao::Parado, Direcao::Parado});
  // sem transição para '0' ou ' ' → rejeita

  mt.setInput("1011");
  mt.run(100);
  expect(true, mt.accepted(), "\"1011\" aceita");
  mt.setInput("0110");
  mt.run(100);
  expect(false, mt.accepted(), "\"0110\" rejeita (comeca com 0)");
  mt.setInput("1");
  mt.run(100);
  expect(true, mt.accepted(), "\"1\" aceita");
  mt.setInput("");
  mt.run(100);
  expect(false, mt.accepted(), "\"\" rejeita (vazio)");
}

// ------------------------------------------------------------
// Teste 2: aceita se o ULTIMO simbolo da entrada é '1'
// ------------------------------------------------------------
static void teste2() {
  std::cout << "\n== Teste 2: aceita se termina com '1' ==\n";
  // 0=skip @, 1=scan D, 2=olha E, 3=aceita
  TwoTapeMT mt(' ', 0, 3);
  mt.addTransition(0, '@', ' ',
                   {1, '@', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, '0', ' ',
                   {1, '0', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, '1', ' ',
                   {1, '1', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, ' ', ' ',
                   {2, ' ', ' ', Direcao::Esquerda, Direcao::Parado});
  mt.addTransition(2, '1', ' ',
                   {3, '1', ' ', Direcao::Parado, Direcao::Parado});
  // sem transicao em (2,'0') nem (2,'@') → rejeita

  mt.setInput("1011");
  mt.run(200);
  expect(true, mt.accepted(), "\"1011\" aceita");
  mt.setInput("1010");
  mt.run(200);
  expect(false, mt.accepted(), "\"1010\" rejeita");
  mt.setInput("1");
  mt.run(200);
  expect(true, mt.accepted(), "\"1\" aceita");
  mt.setInput("0");
  mt.run(200);
  expect(false, mt.accepted(), "\"0\" rejeita");
  mt.setInput("");
  mt.run(200);
  expect(false, mt.accepted(), "\"\" rejeita (vazio)");
}

// ------------------------------------------------------------
// Teste 3: copia a entrada da fita 1 para a fita 2
// ------------------------------------------------------------
static void teste3() {
  std::cout << "\n== Teste 3: copia entrada para a fita 2 ==\n";
  // 0=skip @, 1=copia, 2=aceita
  TwoTapeMT mt(' ', 0, 2);
  mt.addTransition(0, '@', ' ',
                   {1, '@', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, '0', ' ',
                   {1, '0', '0', Direcao::Direita, Direcao::Direita});
  mt.addTransition(1, '1', ' ',
                   {1, '1', '1', Direcao::Direita, Direcao::Direita});
  mt.addTransition(1, ' ', ' ',
                   {2, ' ', ' ', Direcao::Parado, Direcao::Parado});

  mt.setInput("1011");
  mt.run(200);
  expect(true, mt.accepted(), "\"1011\" aceita");
  expect("1011" == tape2String(mt.fita2()), true,
         std::string("fita2 = \"") + tape2String(mt.fita2()) + "\"");

  mt.setInput("0");
  mt.run(200);
  expect(true, mt.accepted(), "\"0\" aceita");
  expect("0" == tape2String(mt.fita2()), true,
         std::string("fita2 = \"") + tape2String(mt.fita2()) + "\"");
}

// ------------------------------------------------------------
// Teste 4: aceita se a entrada tem um numero PAR de '1's
// ------------------------------------------------------------
static void teste4() {
  std::cout << "\n== Teste 4: aceita par numero de '1's ==\n";
  // 0=skip @, 1=qpar, 2=qimpar, 3=aceita
  TwoTapeMT mt(' ', 0, 3);
  mt.addTransition(0, '@', ' ',
                   {1, '@', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, '0', ' ',
                   {1, '0', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, '1', ' ',
                   {2, '1', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(2, '0', ' ',
                   {2, '0', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(2, '1', ' ',
                   {1, '1', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(1, ' ', ' ',
                   {3, ' ', ' ', Direcao::Parado, Direcao::Parado});
  // sem transicao em (2,' ') → rejeita (ímpar)

  mt.setInput("");
  mt.run(200);
  expect(true, mt.accepted(), "\"\" aceita (0 uns)");
  mt.setInput("0");
  mt.run(200);
  expect(true, mt.accepted(), "\"0\" aceita (0 uns)");
  mt.setInput("1");
  mt.run(200);
  expect(false, mt.accepted(), "\"1\" rejeita (1 um)");
  mt.setInput("11");
  mt.run(200);
  expect(true, mt.accepted(), "\"11\" aceita (2 uns)");
  mt.setInput("101");
  mt.run(200);
  expect(true, mt.accepted(), "\"101\" aceita (2 uns)");
  mt.setInput("1011");
  mt.run(200);
  expect(false, mt.accepted(), "\"1011\" rejeita (3 uns)");
}

// ------------------------------------------------------------
// Teste 5: rejeicao por ausencia de transicao + step idempotente
// ------------------------------------------------------------
static void teste5() {
  std::cout << "\n== Teste 5: rejeicao por falta de transicao ==\n";
  TwoTapeMT mt(' ', 0, 1);
  mt.addTransition(0, '@', ' ',
                   {0, '@', ' ', Direcao::Direita, Direcao::Parado});
  mt.addTransition(0, '1', ' ',
                   {1, '1', ' ', Direcao::Parado, Direcao::Parado});
  // '0' e ' ' nao tem transicao → rejeita

  mt.setInput("0");
  mt.run(100);
  expect(false, mt.accepted(), "\"0\" rejeita");
  expect(true, mt.halted(), "halted() = true apos rejeicao");

  auto estadoAntes = mt.currentState();
  auto headAntes = mt.fita1().head();
  mt.step(); // nao deve fazer nada
  expect(estadoAntes == mt.currentState(), true,
         "step() apos halt nao muda estado");
  expect(headAntes == mt.fita1().head(), true,
         "step() apos halt nao move cabeca");

  mt.setInput("1");
  mt.run(100);
  expect(true, mt.accepted(), "\"1\" aceita");
  expect(true, mt.halted(), "halted() = true apos aceitar");
}

// ------------------------------------------------------------
int main() {
  teste0();
  teste1();
  teste2();
  teste3();
  teste4();
  teste5();

  std::cout << "\n==============================\n";
  std::cout << "  Passou: " << passed << "\n";
  std::cout << "  Falhou: " << failed << "\n";
  std::cout << "==============================\n";
  return failed == 0 ? 0 : 1;
}
