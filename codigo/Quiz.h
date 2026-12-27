#ifndef QUIZ_H
#define QUIZ_H

#include <string>
#include <vector>
#include <memory>

class Pergunta {
private:
    std::string texto_;
    std::string op_[4];
    int correta_;            // 0..3
    std::string tema_;

public:
    Pergunta();
    Pergunta(const std::string& texto,
             const std::string& a,
             const std::string& b,
             const std::string& c,
             const std::string& d,
             int correta,
             const std::string& tema);

    const std::string& texto() const;
    const std::string& opcao(int i) const;
    int correta() const;
    const std::string& tema() const;
};

class BancoPerguntas {
private:
    std::vector<Pergunta> perguntas_;

public:
    bool carregarDeFicheiro(const std::string& caminho, const std::string& tema);
    const std::vector<Pergunta>& todas() const;
    size_t tamanho() const;
};

struct ResultadoNivel {
    int total = 0;
    int certas = 0;
    int pontos = 0;
};

struct ResultadoJogador {
    std::string nome;
    int pontosTotais = 0;
    int certasTotais = 0;
    int perguntasTotais = 0;
};

class NivelQuiz {
protected:
    std::string chave_;          // "iniciante" / "intermedio" / "avancado"
    std::string nome_;
    int segundosPorPergunta_;
    int perguntasPorTemaNoJogo_; // 4 => 20 perguntas (4*5)

    std::vector<Pergunta> desporto_, ciencias_, matematica_, informatica_, literatura_;

    bool carregarTema(const std::string& ficheiro, const std::string& tema, std::vector<Pergunta>& destino);
    std::vector<Pergunta> escolherAleatorias(const std::vector<Pergunta>& origem, int n) const;

public:
    NivelQuiz(const std::string& chave, const std::string& nome, int segundos, int porTema);
    virtual ~NivelQuiz() = default;

    virtual bool carregarTudo() = 0;          // polimorfismo
    virtual std::string nomeNivel() const;    // polimorfismo

    ResultadoNivel jogar();                   // 20 perguntas com timeout
};

class NivelIniciante : public NivelQuiz {
public:
    NivelIniciante();
    bool carregarTudo() override;
    std::string nomeNivel() const override;
};

class NivelIntermedio : public NivelQuiz {
public:
    NivelIntermedio();
    bool carregarTudo() override;
    std::string nomeNivel() const override;
};

class NivelAvancado : public NivelQuiz {
public:
    NivelAvancado();
    bool carregarTudo() override;
    std::string nomeNivel() const override;
};

class GestorPontuacoes {
private:
    std::string ficheiro_;

public:
    explicit GestorPontuacoes(const std::string& ficheiro);
    void guardar(const std::string& jogador, const std::string& nivel, const ResultadoNivel& r) const;
    void mostrarUltimas(int n = 10) const;
};

class JogoQuiz {
private:
    GestorPontuacoes gestor_;
    double percentagemParaPassar_;

    bool passou(const ResultadoNivel& r) const;
    bool perguntarSimNao(const std::string& msg) const;

    void mostrarRegras() const;
    void limparEcra() const;

    ResultadoJogador jogarParaUmJogador(const std::string& nomeJogador, int nivelInicial);
    void mostrarRanking(const std::vector<ResultadoJogador>& resultados) const;

public:
    JogoQuiz(const std::string& ficheiroPontuacoes, double percentagemParaPassar = 60.0);
    void menu();
};

void configurarModoConsolaAcessivel(bool ativo) noexcept;

#endif