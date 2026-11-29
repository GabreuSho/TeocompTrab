#pragma once
#include "../2fitaMT.hpp"
#include "parser.hpp"
#include <QtWidgets>
#include <memory>
#include <sstream>

// Desenha as celulas em volta da cabeca.
class FitaView : public QWidget {
public:
  explicit FitaView(QString nome) : nome_(std::move(nome)) {
    setMinimumSize(520, 104);
  }
  void mostrar(const Fita *f) {
    fita_ = f;
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.drawText(4, 16, nome_);
    if (!fita_)
      return;
    const int lado = 44, topo = 24;
    const long long cabem = std::max(1, (width() - 8) / lado);
    const long long cab = (long long)fita_->head();
    const long long ini = std::max(0LL, cab - cabem / 2);
    const auto &cs = fita_->cells();
    for (long long k = 0; k < cabem; ++k) {
      const long long i = ini + k;
      QRect r(4 + (int)k * lado, topo, lado, lado);
      const bool atual = i == cab;
      p.setPen(palette().color(QPalette::Mid));
      p.setBrush(atual ? palette().highlight() : palette().base());
      p.drawRect(r);
      if (i < (long long)cs.size() && cs[i] != ' ') {
        p.setPen(palette().color(atual ? QPalette::HighlightedText
                                       : QPalette::Text));
        p.setFont(QFont("Consolas", 16));
        p.drawText(r, Qt::AlignCenter, QString(QLatin1Char(cs[i])));
      }
      if (atual) {
        p.setPen(palette().color(QPalette::WindowText));
        p.setFont(font());
        p.drawText(QRect(r.x(), topo + lado, lado, 24), Qt::AlignCenter, "▲");
      }
    }
  }

private:
  QString nome_;
  const Fita *fita_ = nullptr;
};

// Usa so a interface publica da TwoTapeMT: setInput, step, halted, accepted.
class Janela : public QWidget {
public:
  static constexpr long long kLimite = 1'000'000;

  Janela() {
    setWindowTitle("Simulador de MT com 2 fitas");
    auto *v = new QVBoxLayout(this);
    auto *topo = new QHBoxLayout;
    auto *abrir = botao("Abrir máquina...", "abrir");
    entrada_->setObjectName("entrada");
    entrada_->setPlaceholderText("palavra de entrada (vazio = ε)");
    topo->addWidget(abrir);
    topo->addWidget(entrada_, 1);
    topo->addWidget(carregar_);
    v->addLayout(topo);
    v->addWidget(arquivo_);
    v->addWidget(f1_);
    v->addWidget(f2_);

    auto *ctl = new QHBoxLayout;
    for (auto *b : {passo_, rodar_, fim_, reiniciar_})
      ctl->addWidget(b);
    ctl->addWidget(new QLabel("Velocidade:"));
    vel_->setRange(1, 60);
    vel_->setValue(5);
    ctl->addWidget(vel_, 1);
    v->addLayout(ctl);
    status_->setObjectName("status");
    v->addWidget(status_);

    tabela_->setColumnCount(8);
    tabela_->setHorizontalHeaderLabels({"Estado", "Lê 1", "Lê 2", "Próximo",
                                        "Escreve 1", "Escreve 2", "Move 1",
                                        "Move 2"});
    tabela_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabela_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabela_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    v->addWidget(tabela_, 1);

    connect(abrir, &QPushButton::clicked, this, [this] {
      pausar();
      auto f = QFileDialog::getOpenFileName(this, "Abrir máquina", "exemplos",
                                            "Máquina de 2 fitas (*.mt2)");
      QString erro;
      if (!f.isEmpty() && !abrirArquivo(f, &erro))
        QMessageBox::warning(this, "Arquivo inválido", erro);
    });
    connect(carregar_, &QPushButton::clicked, this, [this] { carregar(); });
    connect(entrada_, &QLineEdit::returnPressed, this, [this] { carregar(); });
    connect(reiniciar_, &QPushButton::clicked, this, [this] { iniciar(); });
    connect(passo_, &QPushButton::clicked, this, [this] {
      pausar();
      avancar(1);
    });
    connect(rodar_, &QPushButton::clicked, this, [this] {
      if (timer_.isActive())
        pausar();
      else
        timer_.start(1000 / vel_->value());
      atualizar();
    });
    connect(fim_, &QPushButton::clicked, this, [this] {
      pausar();
      avancar(kLimite);
    });
    connect(vel_, &QSlider::valueChanged, this,
            [this](int x) { timer_.setInterval(1000 / x); });
    connect(&timer_, &QTimer::timeout, this, [this] { avancar(1); });
    atualizar();
    resize(760, 620);
  }

  bool abrirArquivo(const QString &caminho, QString *erro) {
    QFile arq(caminho);
    if (!arq.open(QIODevice::ReadOnly)) {
      *erro = "Não foi possível abrir " + caminho;
      return false;
    }
    try {
      std::istringstream in(arq.readAll().toStdString());
      Descricao d = lerMaquina(in);
      auto mt = std::make_unique<TwoTapeMT>(' ', d.inicial, d.aceita);
      for (const auto &r : d.regras)
        mt->addTransition(r.de, r.l1, r.l2, {r.para, r.e1, r.e2, r.m1, r.m2});
      f1_->mostrar(nullptr);
      f2_->mostrar(nullptr);
      mt_ = std::move(mt);
      desc_ = std::move(d);
    } catch (const std::exception &e) {
      *erro = QString::fromUtf8(e.what());
      return false;
    }
    arquivo_->setText(QFileInfo(caminho).fileName());
    preencherTabela();
    palavra_.clear();
    entrada_->clear();
    iniciar();
    return true;
  }

private:
  QPushButton *botao(const QString &t, const char *nome) {
    auto *b = new QPushButton(t, this);
    b->setObjectName(nome);
    return b;
  }

  void carregar() {
    if (!mt_)
      return;
    pausar();
    const auto w = entrada_->text().toStdString();
    const auto erro = validarEntrada(w);
    if (!erro.empty()) {
      status_->setText(QString::fromStdString(erro));
      return;
    }
    palavra_ = w;
    iniciar();
  }

  void iniciar() {
    pausar();
    if (!mt_)
      return;
    mt_->setInput(palavra_);
    passos_ = 0;
    f1_->mostrar(&mt_->fita1());
    f2_->mostrar(&mt_->fita2());
    atualizar();
  }

  void pausar() {
    timer_.stop();
    rodar_->setText("Rodar");
  }

  bool acabou() const { return !mt_ || mt_->halted() || passos_ >= kLimite; }

  void avancar(long long n) {
    for (; n > 0 && !acabou(); --n) {
      mt_->step();
      ++passos_;
    }
    if (acabou())
      pausar();
    atualizar();
  }

  void atualizar() {
    const bool fim = acabou();
    for (auto *b : {passo_, rodar_, fim_})
      b->setEnabled(!fim);
    reiniciar_->setEnabled(mt_ != nullptr);
    carregar_->setEnabled(mt_ != nullptr);
    rodar_->setText(timer_.isActive() ? "Pausar" : "Rodar");
    f1_->update();
    f2_->update();
    if (!mt_) {
      status_->setText("Abra uma máquina para começar.");
      return;
    }
    QString r = "em execução";
    if (mt_->accepted())
      r = "ACEITA";
    else if (mt_->halted())
      r = "REJEITA";
    else if (fim)
      r = "LIMITE DE PASSOS";
    status_->setText(
        QString("Estado: %1   |   Passos: %2   |   %3")
            .arg(QString::fromStdString(desc_.estados[mt_->currentState()]))
            .arg(passos_)
            .arg(r));
    destacar();
  }

  // Seleciona na tabela a transicao que o proximo passo vai usar.
  void destacar() {
    tabela_->clearSelection();
    if (mt_->halted())
      return;
    for (std::size_t i = 0; i < desc_.regras.size(); ++i) {
      const auto &r = desc_.regras[i];
      if (r.de == mt_->currentState() && r.l1 == mt_->fita1().read() &&
          r.l2 == mt_->fita2().read()) {
        tabela_->selectRow((int)i);
        return;
      }
    }
  }

  void preencherTabela() {
    auto s = [](char c) { return QString(QLatin1Char(c == ' ' ? '_' : c)); };
    auto m = [](int x) { return QString(x < 0 ? "E" : x > 0 ? "D" : "P"); };
    tabela_->setRowCount((int)desc_.regras.size());
    int i = 0;
    for (const auto &r : desc_.regras) {
      const QStringList cols{QString::fromStdString(desc_.estados[r.de]),
                             s(r.l1), s(r.l2),
                             QString::fromStdString(desc_.estados[r.para]),
                             s(r.e1), s(r.e2), m(r.m1), m(r.m2)};
      for (int c = 0; c < cols.size(); ++c)
        tabela_->setItem(i, c, new QTableWidgetItem(cols[c]));
      ++i;
    }
  }

  std::unique_ptr<TwoTapeMT> mt_;
  Descricao desc_;
  std::string palavra_;
  long long passos_ = 0;
  QTimer timer_;
  FitaView *f1_ = new FitaView("Fita 1"), *f2_ = new FitaView("Fita 2");
  QLineEdit *entrada_ = new QLineEdit(this);
  QLabel *arquivo_ = new QLabel("Nenhuma máquina aberta", this);
  QLabel *status_ = new QLabel(this);
  QSlider *vel_ = new QSlider(Qt::Horizontal, this);
  QTableWidget *tabela_ = new QTableWidget(this);
  QPushButton *carregar_ = botao("Carregar", "carregar");
  QPushButton *passo_ = botao("Passo", "passo");
  QPushButton *rodar_ = botao("Rodar", "rodar");
  QPushButton *fim_ = botao("Até o fim", "fim");
  QPushButton *reiniciar_ = botao("Reiniciar", "reiniciar");
};
