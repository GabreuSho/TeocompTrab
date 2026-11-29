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
    tabela_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabela_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    v->addWidget(tabela_, 1);

    auto *ed = new QHBoxLayout;
    ed->addWidget(new QLabel("Inicial:"));
    ed->addWidget(inicial_);
    ed->addWidget(new QLabel("Aceita:"));
    ed->addWidget(aceita_);
    for (auto *b : {mais_, menos_, aplicar_, salvar_})
      ed->addWidget(b);
    v->addLayout(ed);
    inicial_->setObjectName("inicial");
    aceita_->setObjectName("aceita");
    tabela_->setObjectName("tabela");

    connect(tabela_, &QTableWidget::cellDoubleClicked, this,
            [this] { pausar(); });
    connect(tabela_, &QTableWidget::itemChanged, this, [this] { editou(); });
    connect(inicial_, &QLineEdit::textEdited, this, [this] { editou(); });
    connect(aceita_, &QLineEdit::textEdited, this, [this] { editou(); });
    connect(mais_, &QPushButton::clicked, this, [this] {
      const int n = tabela_->rowCount();
      tabela_->insertRow(n);
      for (int c = 0; c < 8; ++c)
        tabela_->setItem(n, c, new QTableWidgetItem);
      tabela_->setCurrentCell(n, 0);
      editou();
    });
    connect(menos_, &QPushButton::clicked, this, [this] {
      if (tabela_->currentRow() < 0)
        return;
      tabela_->removeRow(tabela_->currentRow());
      editou();
    });
    connect(aplicar_, &QPushButton::clicked, this, [this] { aplicar(); });
    connect(salvar_, &QPushButton::clicked, this, [this] { salvar(); });

    connect(abrir, &QPushButton::clicked, this, [this] {
      pausar();
      if (!podeDescartar())
        return;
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
      usar(lerMaquina(in));
    } catch (const std::exception &e) {
      *erro = QString::fromUtf8(e.what());
      return false;
    }
    arquivo_->setText(QFileInfo(caminho).fileName());
    preencherTabela();
    naoSalvo_ = false;
    palavra_.clear();
    entrada_->clear();
    iniciar();
    return true;
  }

  // Grava a maquina em uso; chame aplicar() antes se houver edicao pendente.
  bool salvarEm(const QString &caminho) {
    QSaveFile arq(caminho);
    if (!arq.open(QIODevice::WriteOnly))
      return false;
    arq.write(textoDaTabela().toUtf8());
    if (!arq.commit())
      return false;
    naoSalvo_ = false;
    arquivo_->setText(QFileInfo(caminho).fileName());
    return true;
  }

protected:
  void closeEvent(QCloseEvent *e) override {
    pausar();
    if (podeDescartar())
      e->accept();
    else
      e->ignore();
  }

private:
  bool podeDescartar() {
    return !naoSalvo_ ||
           QMessageBox::question(this, "Alterações não salvas",
                                 "Descartar as alterações da máquina?") ==
               QMessageBox::Yes;
  }

  void editou() {
    if (preenchendo_)
      return;
    pausar();
    sujo_ = naoSalvo_ = true;
    atualizar();
  }

  // Celula vazia nas colunas de simbolo (le/escreve) vale como branco.
  QString celula(int l, int c) const {
    auto *i = tabela_->item(l, c);
    const QString t = i ? i->text().trimmed() : QString();
    const bool ehSimbolo = c == 1 || c == 2 || c == 4 || c == 5;
    return t.isEmpty() && ehSimbolo ? QString("_") : t;
  }

  // As regras vem primeiro para que "linha N" do erro seja a linha N da tabela.
  QString textoDaTabela() const {
    QString t;
    for (int l = 0; l < tabela_->rowCount(); ++l) {
      QStringList c;
      for (int k = 0; k < 8; ++k)
        c << celula(l, k);
      c.insert(3, "->");
      t += c.join(' ') + '\n';
    }
    return t + "inicial: " + inicial_->text().trimmed() +
           "\naceita: " + aceita_->text().trimmed() + '\n';
  }

  bool aplicar() {
    pausar();
    try {
      for (int l = 0; l < tabela_->rowCount(); ++l) {
        for (int c = 0; c < 8; ++c)
          if (celula(l, c).isEmpty() || celula(l, c).contains(' '))
            throw std::runtime_error("linha " + std::to_string(l + 1) +
                                     ": estado ou movimento vazio, ou "
                                     "célula com espaço");
        if (celula(l, 0).startsWith("//"))
          throw std::runtime_error("linha " + std::to_string(l + 1) +
                                   ": estado não pode começar com //");
      }
      std::istringstream in(textoDaTabela().toStdString());
      usar(lerMaquina(in));
    } catch (const std::exception &e) {
      status_->setText("Erro: " + QString::fromUtf8(e.what()));
      return false;
    }
    preencherTabela(); // mostra "_" onde a celula estava vazia
    iniciar();
    return true;
  }

  void salvar() {
    if (!aplicar())
      return;
    auto f = QFileDialog::getSaveFileName(this, "Salvar máquina", "exemplos",
                                          "Máquina de 2 fitas (*.mt2)");
    if (f.isEmpty())
      return;
    if (!f.endsWith(".mt2"))
      f += ".mt2";
    if (!salvarEm(f))
      QMessageBox::warning(this, "Erro", "Não foi possível salvar " + f);
  }

  // Troca a maquina em uso. Se algo lancar excecao, a atual continua valendo.
  void usar(Descricao d) {
    auto mt = std::make_unique<TwoTapeMT>(' ', d.inicial, d.aceita);
    for (const auto &r : d.regras)
      mt->addTransition(r.de, r.l1, r.l2, {r.para, r.e1, r.e2, r.m1, r.m2});
    pausar();
    f1_->mostrar(nullptr);
    f2_->mostrar(nullptr);
    mt_ = std::move(mt);
    desc_ = std::move(d);
    sujo_ = false;
  }

  QPushButton *botao(const QString &t, const char *nome) {
    auto *b = new QPushButton(t, this);
    b->setObjectName(nome);
    return b;
  }

  void carregar() {
    pausar();
    const auto w = entrada_->text().toStdString();
    const auto erro = validarEntrada(w);
    if (!erro.empty()) {
      status_->setText(QString::fromStdString(erro));
      return;
    }
    if (sujo_ && !aplicar())
      return;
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

  bool acabou() const { return !mt_ || sujo_ || mt_->halted() || passos_ >= kLimite; }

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
    reiniciar_->setEnabled(mt_ && !sujo_);
    carregar_->setEnabled(mt_ || sujo_);
    rodar_->setText(timer_.isActive() ? "Pausar" : "Rodar");
    f1_->update();
    f2_->update();
    if (!mt_ && !sujo_) {
      status_->setText("Abra uma máquina para começar.");
      return;
    }
    if (sujo_) {
      status_->setText("Máquina editada: clique em Aplicar.");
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
    preenchendo_ = true;
    inicial_->setText(QString::fromStdString(desc_.estados[desc_.inicial]));
    aceita_->setText(QString::fromStdString(desc_.estados[desc_.aceita]));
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
    preenchendo_ = false;
  }

  std::unique_ptr<TwoTapeMT> mt_;
  Descricao desc_;
  std::string palavra_;
  long long passos_ = 0;
  bool sujo_ = false;        // tabela difere da maquina em uso
  bool naoSalvo_ = false;    // ha edicao nao gravada em arquivo
  bool preenchendo_ = false; // ignora itemChanged ao preencher a tabela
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
  QLineEdit *inicial_ = new QLineEdit(this), *aceita_ = new QLineEdit(this);
  QPushButton *mais_ = botao("+ Transição", "mais");
  QPushButton *menos_ = botao("− Transição", "menos");
  QPushButton *aplicar_ = botao("Aplicar", "aplicar");
  QPushButton *salvar_ = botao("Salvar...", "salvar");
};
