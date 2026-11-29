#include "janela.hpp"

int main(int argc, char **argv) {
  QApplication app(argc, argv);
  Janela j;
  if (argc > 1) {
    QString erro;
    if (!j.abrirArquivo(app.arguments().at(1), &erro))
      QMessageBox::warning(nullptr, "Arquivo inválido", erro);
  }
  j.show();
  return app.exec();
}
