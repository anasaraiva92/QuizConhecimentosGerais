#include "QuestionSpeechWorker.hpp"
#include <fstream>
#include "QuestionPreparation.hpp"
#include "SpeechIntegration.h"
#include "GameplaySpeechBridge.h"
#include "GameplaySpeechClassification.h"
#include "SpeechPresenter.h"
#include "NvdaClient.h"
#include "QuestionSsmlComposer.hpp"
#include "QuestionSpeechNormalizer.hpp"
#include "NvdaSsmlSync.hpp"
#include <filesystem>
#include <chrono>
#include <fstream>
#include <stdexcept>
#include "Quiz.h"
#include "MessagePresenter.h"
#include "GameInput.h"
#include "ConsoleModeGuard.h"
#include <optional>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <limits>
#include <cstdlib>

using namespace std;
static unsigned long long speechEpoch = 0;
static quiz::GameplaySpeechPhase speechPhase = quiz::GameplaySpeechPhase::MainMenu;
static std::uint64_t speechPlayer = 0;
static std::uint64_t speechLevel = 0;
static std::uint64_t speechQuestion = 0;

static void definirFaseFala(
    quiz::GameplaySpeechPhase phase,
    std::uint64_t player = 0,
    std::uint64_t level = 0,
    std::uint64_t question = 0) {
    speechPhase = phase;
    speechPlayer = player;
    speechLevel = level;
    speechQuestion = question;
    ++speechEpoch;
}

static void mudarFaseFala(quiz::GameplaySpeechPhase phase) {
    definirFaseFala(phase, speechPlayer, speechLevel, speechQuestion);
}
static bool modoConsolaAcessivelAtivo = true;
void configurarModoConsolaAcessivel(bool ativo) noexcept {
    modoConsolaAcessivelAtivo = ativo;
}
static bool modoConsolaAcessivel() noexcept {
    return modoConsolaAcessivelAtivo;
}
// Direct NVDA synthesis remains disabled in this integrated build.
static bool modoFalaInterativo() {
    return false;
}

static void apresentarMensagem(quiz::MessageKind tipo, const std::string& texto, bool prompt) {
    static quiz::MessagePresenter presenter(std::cout, std::cerr);
    static quiz::NvdaClient client;
    static quiz::GameplaySpeechBridge integration;
    static std::optional<unsigned long long> activeEpoch;
    static const bool requested = modoFalaInterativo();
    static bool degraded = false;
    const quiz::Message message{tipo,{texto},prompt};
    const auto writeConsole = [&]() {
        DWORD mode=0;
        if ((!requested || degraded) && tipo==quiz::MessageKind::Menu &&
            GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),&mode)) {
            bool ok=true; std::size_t start=0;
            while(start<texto.size()) {
                const auto end=texto.find('\n',start);
                const auto length=end==std::string::npos?texto.size()-start:end-start+1;
                ok=presenter.present({tipo,{texto.substr(start,length)},true}) && ok;
                start+=length; if(start<texto.size()) Sleep(250);
            }
            if(!prompt) ok=presenter.present({tipo,{""},false}) && ok;
            return ok;
        }
        return presenter.present(message);
    };
    if(!requested || !quiz::directGameplaySpeechEnabled(tipo)) {
        writeConsole(); return;
    }
    const auto formatted=quiz::MessagePresenter::format(message);
    try {
        if(!integration.active() || !activeEpoch || *activeEpoch!=speechEpoch) {
            integration.begin(speechPhase, speechPlayer, speechLevel, speechQuestion);
            activeEpoch=speechEpoch;
        }
        if(integration.pending()!=0) {
            integration.close();
            activeEpoch.reset();
            degraded=true;
            writeConsole(); return;
        }
        const auto context=integration.current();
        const auto category = quiz::classifyGameplayMessage(tipo, speechPhase);
        const auto queued = integration.pushPrioritized(
            context.id, formatted, category, false);
        if(queued != quiz::PriorityPushResult::Accepted) {
            writeConsole(); return;
        }
    } catch(...) {
        activeEpoch.reset();
        writeConsole(); return;
    }
    const auto result=integration.dispatch([&](std::string_view value){
        if(value==std::string_view(formatted)) return writeConsole();
        return presenter.present({tipo,{std::string(value)},true});
    },[&](std::string_view value){
        if(value!=std::string_view(formatted)) return false;
        if(!client.loaded()) {
            wchar_t path[32768]{};
            const DWORD n=GetModuleFileNameW(nullptr,path,32768);
            if(n==0 || n>=32768 || !client.load(std::filesystem::path(path).parent_path()/L"nvdaControllerClient.dll")) return false;
        }
        return client.speakText(value)==ERROR_SUCCESS;
    });
    if(result) degraded=!result->accepted;
}





static std::string categoriaNormalizacaoSSML(
    const std::string& categoria
) {
    if (categoria == u8"Ciências") return "ciencias";
    if (categoria == u8"Informática") return "informatica";
    if (categoria == u8"Matemática") return "matematica";
    if (categoria == "Desporto") return "desporto";
    if (categoria == "Literatura") return "literatura";
    return "";
}

static bool apresentarPergunta(
    const Pergunta& pergunta,
    int numero,
    int total,
    int segundos,
    const std::string& nivel,
    const std::string& textoVisual,
    bool /*modoAcessivel*/,
    bool /*repeticao*/ = false
) {
    if (!modoConsolaAcessivel()) {
        apresentarMensagem(
            quiz::MessageKind::Question,
            textoVisual,
            true
        );
        return true;
    }

        try {
            using namespace quiz::accessibility;
            const auto categoria =
                categoriaNormalizacaoSSML(pergunta.tema());
            std::ostringstream natural;
            natural
                << "\nPergunta numero "
                << numero
                << " de "
                << total
                << ". Categoria: "
                << pergunta.tema()
                << ". Nivel: "
                << nivel
                << ". "
                << QuestionSpeechNormalizer::normalize(
                    pergunta.texto(),
                    categoria
                )
                << " ";
            const char* labels[4] = {
                "A", "B", "C", "D"
            };
            for (int i = 0; i < 4; ++i) {
                natural
                    << "Opcao "
                    << labels[i]
                    << ". "
                    << QuestionSpeechNormalizer::normalize(
                        pergunta.opcao(i),
                        categoria
                    )
                    << ". ";
            }
            natural
                << "Para repetir, prima R e Enter. "
                << "Depois de consultar toda a pergunta, "
                << "prima C e Enter. "
                << "Prima novamente Enter para iniciar "
                << "os "
                << segundos
                << " segundos.\n";
            std::cout
                << natural.str()
                << std::flush;
            
        } catch (...) {
            std::string fallback = textoVisual;
            const auto instructions = fallback.find(
                "Para repetir, prima R e Enter."
            );
            if (instructions != std::string::npos) {
                fallback.erase(instructions);
            }
            std::cout
                << fallback
                << "\nPara repetir, prima R e Enter. "
                << "Se consultou toda a pergunta, "
                << "prima C e Enter. "
                << "Prima novamente Enter para iniciar o tempo.\n"
                << std::flush;
            
        }
        return false;
    
}



static quiz::GameInput& gestorEntrada() {
    static quiz::GameInput input(
        GetStdHandle(STD_INPUT_HANDLE)
    );
    return input;
}
static bool entradaInterrompida = false;
static bool entradaEncerrada() {
    return entradaInterrompida ||
           gestorEntrada().ended();
}
static quiz::GameInputResult lerEntrada(
    std::optional<int> segundos = std::nullopt
) {
    cout << flush;
    auto resultado = gestorEntrada().readLine(segundos);
    ++speechEpoch;
    switch (resultado.status) {
        case quiz::InputStatus::EndOfInput:
        case quiz::InputStatus::Cancelled:
        case quiz::InputStatus::InputError:
        case quiz::InputStatus::UnsupportedInput:
        case quiz::InputStatus::InvalidTimer:
            entradaInterrompida = true;
            break;
        default:
            break;
    }
    return resultado;
}
static bool lerInteiro(const string& texto, int& valor) {
    istringstream entrada(texto);
    if (!(entrada >> valor)) {
        return false;
    }
    entrada >> ws;
    return entrada.eof();
}
static void anunciarEncerramentoEntrada() {
    {
        std::ostringstream bloco;
        bloco << "\nEntrada encerrada. A sair em segurança.\n";
        apresentarMensagem(quiz::MessageKind::Warning, bloco.str(), true);
    }
}

// utilidades internas
static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static vector<string> split(const string& s, char delim) {
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == delim) { out.push_back(cur); cur.clear(); }
        else cur.push_back(c);
    }
    out.push_back(cur);
    return out;
}

static bool letraParaIndice(const string& s, int& idx) {
    const string resposta = trim(s);
    if (resposta.size() != 1) return false;

    const char c = resposta[0];

    switch (c) {
        case 'A': case 'a': idx = 0; return true;
        case 'B': case 'b': idx = 1; return true;
        case 'C': case 'c': idx = 2; return true;
        case 'D': case 'd': idx = 3; return true;
        default: return false;
    }
}


static string timestampAgora() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    ostringstream oss;
    oss << (lt->tm_year + 1900) << "-"
        << setw(2) << setfill('0') << (lt->tm_mon + 1) << "-"
        << setw(2) << setfill('0') << lt->tm_mday << " "
        << setw(2) << setfill('0') << lt->tm_hour << ":"
        << setw(2) << setfill('0') << lt->tm_min << ":"
        << setw(2) << setfill('0') << lt->tm_sec;
    return oss.str();
}

// Pergunta
Pergunta::Pergunta() : correta_(0) {
    op_[0] = op_[1] = op_[2] = op_[3] = "";
}

Pergunta::Pergunta(const string& texto,
                   const string& a,
                   const string& b,
                   const string& c,
                   const string& d,
                   int correta,
                   const string& tema)
    : texto_(texto), correta_(correta), tema_(tema) {
    op_[0] = a; op_[1] = b; op_[2] = c; op_[3] = d;
}

const string& Pergunta::texto() const { return texto_; }
const string& Pergunta::opcao(int i) const { return op_[i]; }
int Pergunta::correta() const { return correta_; }
const string& Pergunta::tema() const { return tema_; }

// BancoPerguntas
bool BancoPerguntas::carregarDeFicheiro(const string& caminho, const string& tema) {
    ifstream f(caminho);
    if (!f.is_open()) {
        {
            std::ostringstream bloco;
            bloco << "ERRO: não foi possível abrir: " << caminho << "\n";
            apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
        }
        return false;
    }

    string line;
    int lineNo = 0;
    while (getline(f, line)) {
        lineNo++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        auto parts = split(line, '|');
        if (parts.size() != 6) {
            {
                std::ostringstream bloco;
                bloco << "Aviso: formato inválido em " << caminho << " linha " << lineNo << "\n";
                apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
            }
            continue;
        }

        int idx;
        if (!letraParaIndice(trim(parts[5]), idx)) {
            {
                std::ostringstream bloco;
                bloco << "Aviso: resposta correta inválida em " << caminho << " linha " << lineNo << "\n";
                apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
            }
            continue;
        }

        perguntas_.emplace_back(trim(parts[0]),
                                trim(parts[1]),
                                trim(parts[2]),
                                trim(parts[3]),
                                trim(parts[4]),
                                idx,
                                tema);
    }

    return true;
}

const vector<Pergunta>& BancoPerguntas::todas() const { return perguntas_; }
size_t BancoPerguntas::tamanho() const { return perguntas_.size(); }

// NivelQuiz (base)
NivelQuiz::NivelQuiz(const string& chave, const string& nome, int segundos, int porTema)
    : chave_(chave), nome_(nome), segundosPorPergunta_(segundos), perguntasPorTemaNoJogo_(porTema) {}

string NivelQuiz::nomeNivel() const { return nome_; }

bool NivelQuiz::carregarTema(const string& ficheiro, const string& tema, vector<Pergunta>& destino) {
    BancoPerguntas b;
    if (!b.carregarDeFicheiro(ficheiro, tema)) return false;
    destino = b.todas();
    return true;
}

vector<Pergunta> NivelQuiz::escolherAleatorias(const vector<Pergunta>& origem, int n) const {
    vector<int> idx(origem.size());
    iota(idx.begin(), idx.end(), 0);

    random_device rd;
    mt19937 gen(rd());
    shuffle(idx.begin(), idx.end(), gen);

    vector<Pergunta> out;
    out.reserve(n);
    for (int i = 0; i < n; i++) out.push_back(origem[idx[i]]);
    return out;
}

ResultadoNivel NivelQuiz::jogar() {
    ResultadoNivel r;
    r.total = perguntasPorTemaNoJogo_ * 5;

    auto okTema = [&](const vector<Pergunta>& v, const string& tema) -> bool {
        if ((int)v.size() < perguntasPorTemaNoJogo_) {
            {
                std::ostringstream bloco;
                bloco << "ERRO: no nível " << nome_ << ", tema " << tema
                 << " tem " << v.size() << " perguntas; precisa de "
                 << perguntasPorTemaNoJogo_ << ".\n";
                apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
            }
            return false;
        }
        return true;
    };

    if (!okTema(desporto_, "Desporto") ||
        !okTema(ciencias_, "Ciências") ||
        !okTema(matematica_, "Matemática") ||
        !okTema(informatica_, "Informática") ||
        !okTema(literatura_, "Literatura")) {
        r.total = 0;
        return r;
    }

    vector<Pergunta> selecionadas;
    auto a = escolherAleatorias(desporto_, perguntasPorTemaNoJogo_);
    auto b = escolherAleatorias(ciencias_, perguntasPorTemaNoJogo_);
    auto c = escolherAleatorias(matematica_, perguntasPorTemaNoJogo_);
    auto d = escolherAleatorias(informatica_, perguntasPorTemaNoJogo_);
    auto e = escolherAleatorias(literatura_, perguntasPorTemaNoJogo_);
    selecionadas.insert(selecionadas.end(), a.begin(), a.end());
    selecionadas.insert(selecionadas.end(), b.begin(), b.end());
    selecionadas.insert(selecionadas.end(), c.begin(), c.end());
    selecionadas.insert(selecionadas.end(), d.begin(), d.end());
    selecionadas.insert(selecionadas.end(), e.begin(), e.end());

    random_device rd;
    mt19937 gen(rd());
    shuffle(selecionadas.begin(), selecionadas.end(), gen);

    {
        std::ostringstream bloco;
        bloco << "\n==============================\n";
        apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
    }
    {
        std::ostringstream bloco;
        bloco << "Nível: " << nome_ << "\n";
        apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
    }
    {
        std::ostringstream bloco;
        bloco << "Perguntas: " << r.total << " (" << perguntasPorTemaNoJogo_ << " por tema)\n";
        apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
    }
    {
        std::ostringstream bloco;
        bloco << "Tempo: " << segundosPorPergunta_ << "s | +10 por certa\n";
        apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
    }
    {
        std::ostringstream bloco;
        bloco << "==============================\n";
        apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
    }

    if (entradaEncerrada()) {
        return ResultadoNivel{};
    }

    for (int i = 0; i < r.total; i++) {
        if (entradaEncerrada()) {
            return ResultadoNivel{};
        }
        const auto& p = selecionadas[i];
        const bool aguardarPreparacao = modoConsolaAcessivel();
        std::string textoPergunta;
        bool leituraPerguntaConcluida = false;
        definirFaseFala(quiz::GameplaySpeechPhase::QuestionPreparation, speechPlayer, speechLevel, static_cast<std::uint64_t>(i + 1));

        {
            std::ostringstream bloco;
        bloco << "\n(" << (i + 1) << "/" << r.total << ") [" << p.tema() << "]\n";
        bloco << p.texto() << "\n";
        bloco << "A) " << p.opcao(0) << "\n";
        bloco << "B) " << p.opcao(1) << "\n";
        bloco << "C) " << p.opcao(2) << "\n";
        bloco << "D) " << p.opcao(3) << "\n";
        if (aguardarPreparacao) {
            bloco << "Para repetir, prima R e Enter. "
                  << "Prima Enter quando estiver preparado. "
                  << "O tempo de " << segundosPorPergunta_
                  << " segundos comeca depois.\n";
        } else {
            bloco << "Resposta (A/B/C/D) - tem "
                  << segundosPorPergunta_ << "s: ";
        }
            textoPergunta = bloco.str();
            leituraPerguntaConcluida = apresentarPergunta(
                p,
                i + 1,
                r.total,
                segundosPorPergunta_,
                nome_,
                textoPergunta,
                aguardarPreparacao
            );
        }

        if (aguardarPreparacao) {
            const bool preparado =
                quiz::awaitQuestionReadyAfterSpeech(
                    leituraPerguntaConcluida,
                    [] {
                        return lerEntrada();
                    },
                    [] {
                        return entradaEncerrada();
                    },
                    [&](quiz::QuestionReadyNotice notice) {
                        if (
                            notice ==
                            quiz::QuestionReadyNotice::SpeechIncomplete
                        ) {
                            

                            std::cout
                                << u8"\nA leitura não foi confirmada. "
                                << u8"O temporizador continua parado. "
                                << u8"Prima R e Enter para repetir "
                                << u8"ou C e Enter se já consultou "
                                << u8"a pergunta por outro meio.\n"
                                << std::flush;
                        }
                        else if (
                            notice ==
                            quiz::QuestionReadyNotice::ManualConfirmed
                        ) {
                            

                            std::cout
                                << u8"\nLeitura alternativa confirmada. "
                                << u8"Prima Enter quando estiver preparado.\n"
                                << std::flush;
                        }
                        else {
                            std::cout
                                << u8"\nPrima R e Enter para repetir, "
                                << u8"ou apenas Enter para iniciar o tempo.\n"
                                << std::flush;
                        }
                    },
                    [&] {
                        leituraPerguntaConcluida =
                            apresentarPergunta(
                                p,
                                i + 1,
                                r.total,
                                segundosPorPergunta_,
                                nome_,
                                textoPergunta,
                                aguardarPreparacao, true
                            );
                        return leituraPerguntaConcluida;
                    }
                );
            if (!preparado) {
                entradaInterrompida = true;
                return ResultadoNivel{};
            }
            

            std::cout << "Resposta (A/B/C/D): " << std::flush;
        }
        mudarFaseFala(quiz::GameplaySpeechPhase::AwaitingAnswer);
        


            const auto leitura = lerEntrada(segundosPorPergunta_);

            

        mudarFaseFala(quiz::GameplaySpeechPhase::AnswerEvaluation);
        if (entradaEncerrada() &&
            !leitura.endOfInputAfterLine) {
            return ResultadoNivel{};
        }
        if (leitura.status == quiz::InputStatus::Timeout) {
            {
                std::ostringstream bloco;
            bloco << "\nTempo esgotado! Sem resposta.\n";
            bloco << "Correta: " << char('A' + p.correta()) << "\n";
                mudarFaseFala(quiz::GameplaySpeechPhase::ShowingResult);
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
            continue;
        }

        const string resp = trim(leitura.text);
        int escolha;
        if (!leitura.hasLine() ||
            !letraParaIndice(resp, escolha)) {
            {
                std::ostringstream bloco;
            bloco << "Resposta inválida. Conta como errada.\n";
            bloco << "Correta: " << char('A' + p.correta()) << "\n";
                mudarFaseFala(quiz::GameplaySpeechPhase::ShowingResult);
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
            continue;
        }

        if (escolha == p.correta()) {
            {
                std::ostringstream bloco;
            bloco << "Certa! +10 pontos.\n";
                mudarFaseFala(quiz::GameplaySpeechPhase::ShowingResult);
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
            r.certas++;
            r.pontos += 10;
        } else {
            {
                std::ostringstream bloco;
            bloco << "Errada. Correta: " << char('A' + p.correta()) << "\n";
                mudarFaseFala(quiz::GameplaySpeechPhase::ShowingResult);
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
        }
    }

    return r;
}

// Níveis derivados
NivelIniciante::NivelIniciante()
    : NivelQuiz("iniciante", "Iniciante", 20, 4) {}

bool NivelIniciante::carregarTudo() {
    return carregarTema("perguntas/iniciante_desporto.txt", "Desporto", desporto_) &&
           carregarTema("perguntas/iniciante_ciencias.txt", "Ciências", ciencias_) &&
           carregarTema("perguntas/iniciante_matematica.txt", "Matemática", matematica_) &&
           carregarTema("perguntas/iniciante_informatica.txt", "Informática", informatica_) &&
           carregarTema("perguntas/iniciante_literatura.txt", "Literatura", literatura_);
}
string NivelIniciante::nomeNivel() const { return "Iniciante"; }

NivelIntermedio::NivelIntermedio()
    : NivelQuiz("intermedio", "Intermédio", 20, 4) {}

bool NivelIntermedio::carregarTudo() {
    return carregarTema("perguntas/intermedio_desporto.txt", "Desporto", desporto_) &&
           carregarTema("perguntas/intermedio_ciencias.txt", "Ciências", ciencias_) &&
           carregarTema("perguntas/intermedio_matematica.txt", "Matemática", matematica_) &&
           carregarTema("perguntas/intermedio_informatica.txt", "Informática", informatica_) &&
           carregarTema("perguntas/intermedio_literatura.txt", "Literatura", literatura_);
}
string NivelIntermedio::nomeNivel() const { return "Intermédio"; }

NivelAvancado::NivelAvancado()
    : NivelQuiz("avancado", "Avançado", 20, 4) {}

bool NivelAvancado::carregarTudo() {
    return carregarTema("perguntas/avancado_desporto.txt", "Desporto", desporto_) &&
           carregarTema("perguntas/avancado_ciencias.txt", "Ciências", ciencias_) &&
           carregarTema("perguntas/avancado_matematica.txt", "Matemática", matematica_) &&
           carregarTema("perguntas/avancado_informatica.txt", "Informática", informatica_) &&
           carregarTema("perguntas/avancado_literatura.txt", "Literatura", literatura_);
}
string NivelAvancado::nomeNivel() const { return "Avançado"; }

// GestorPontuacoes
GestorPontuacoes::GestorPontuacoes(const string& ficheiro) : ficheiro_(ficheiro) {}

void GestorPontuacoes::guardar(const string& jogador, const string& nivel, const ResultadoNivel& r) const {
    ofstream out(ficheiro_, ios::app);
    if (!out.is_open()) return;

    double perc = (r.total > 0) ? (100.0 * r.certas / r.total) : 0.0;

    out << timestampAgora()
        << " | " << jogador
        << " | Nivel: " << nivel
        << " | Pontos: " << r.pontos
        << " | Certas: " << r.certas << "/" << r.total
        << " | " << fixed << setprecision(1) << perc << "%\n";
}

void GestorPontuacoes::mostrarUltimas(int n) const {
    ifstream in(ficheiro_);
    if (!in.is_open()) {
        {
            std::ostringstream bloco;
        bloco << "Ainda não existe ficheiro de pontuações.\n";
            bloco << "Prima Enter para regressar ao menu. /menu para repetir.\n";
            apresentarMensagem(quiz::MessageKind::Menu, bloco.str(), true);
        }
        return;
    }

    vector<string> linhas;
    string s;
    while (getline(in, s)) {
        if (!trim(s).empty()) linhas.push_back(s);
    }

    {
        std::ostringstream bloco;
    bloco << "\n--- Últimas pontuações (" << n << ") ---\n";
    int start = (int)linhas.size() - n;
    if (start < 0) start = 0;
    for (int i = start; i < (int)linhas.size(); i++) {
        bloco << linhas[i] << "\n";
    }
        if (linhas.empty()) bloco << "Ainda não existem pontuações registadas.\n";
        bloco << "Prima Enter para regressar ao menu. /menu para repetir.\n";
        apresentarMensagem(quiz::MessageKind::Menu, bloco.str(), true);
    }
}

// JogoQuiz
JogoQuiz::JogoQuiz(const string& ficheiroPontuacoes, double percentagemParaPassar)
    : gestor_(ficheiroPontuacoes), percentagemParaPassar_(percentagemParaPassar) {}

bool JogoQuiz::passou(const ResultadoNivel& r) const {
    if (r.total <= 0) return false;
    double perc = 100.0 * r.certas / r.total;
    return perc >= percentagemParaPassar_;
}

bool JogoQuiz::perguntarSimNao(const string& msg) const {
    {
        std::ostringstream bloco;
        bloco << msg << " (s/n): ";
        apresentarMensagem(quiz::MessageKind::Prompt, bloco.str(), true);
    }
    const auto leitura = lerEntrada();
    if (!leitura.hasLine()) {
        return false;
    }
    string a = trim(leitura.text);
    if (a.empty()) return false;
    char c = (char)tolower((unsigned char)a[0]);
    return c == 's';
}

void JogoQuiz::mostrarRegras() const {
    {
        std::ostringstream bloco;
    bloco << "\n=========== REGRAS DO QUIZ ===========\n";
    bloco << "Níveis: Iniciante, Intermédio, Avançado\n";
    bloco << "Temas: Desporto, Ciências, Matemática, Informática, Literatura\n";
    bloco << "Banco por nível: 50 perguntas (10 por tema)\n";
    bloco << "Jogo por nível: 20 perguntas (4 por tema), aleatórias\n";
    bloco << "Tempo por pergunta: 20 segundos\n";
    bloco << "Pontuação: +10 por resposta certa, 0 por errada ou sem resposta\n";
    bloco << "Se o tempo terminar, fica sem responder a essa pergunta\n";
    bloco << "Para passar: mínimo " << percentagemParaPassar_ << "% de respostas certas\n";
    bloco << "Pontuações guardadas em: pontuacoes.txt\n";
    bloco << "======================================\n";
        auto texto = bloco.str();
        if (!texto.empty() && texto.back() == '\n') texto.pop_back();
        texto += "\nPrima Enter para regressar ao menu.";
        apresentarMensagem(quiz::MessageKind::Menu, texto, false);
    }
}

void JogoQuiz::limparEcra() const {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

ResultadoJogador JogoQuiz::jogarParaUmJogador(const string& nomeJogador, int nivelInicial) {
    ResultadoJogador res;
    res.nome = nomeJogador;

    unique_ptr<NivelQuiz> niveis[3];
    niveis[0] = make_unique<NivelIniciante>();
    niveis[1] = make_unique<NivelIntermedio>();
    niveis[2] = make_unique<NivelAvancado>();

    for (int i = nivelInicial - 1; i < 3; i++) {
        NivelQuiz& nivel = *niveis[i];
        definirFaseFala(quiz::GameplaySpeechPhase::LevelSelection, speechPlayer, static_cast<std::uint64_t>(i + 1));

        if (!nivel.carregarTudo()) {
            {
                std::ostringstream bloco;
                bloco << "\nERRO: não foi possível carregar perguntas do nível " << nivel.nomeNivel()
                 << ". Verifique a pasta ./perguntas/\n";
                apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
            }
            break;
        }

        ResultadoNivel r = nivel.jogar();
        if (r.total == 0) break;

        res.pontosTotais += r.pontos;
        res.certasTotais += r.certas;
        res.perguntasTotais += r.total;

        definirFaseFala(quiz::GameplaySpeechPhase::LevelCompleted, speechPlayer, speechLevel);
        double percNivel = 100.0 * r.certas / r.total;

        {
            std::ostringstream bloco;
        bloco << "\n=== FIM DO NÍVEL " << nivel.nomeNivel() << " (" << nomeJogador << ") ===\n";
        bloco << "Pontos no nível: " << r.pontos << "\n";
        bloco << "Certas: " << r.certas << "/" << r.total
             << " (" << fixed << setprecision(1) << percNivel << "%)\n";
            apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
        }

        gestor_.guardar(nomeJogador, nivel.nomeNivel(), r);

        if (!passou(r)) {
            {
                std::ostringstream bloco;
            bloco << "Não passou (mínimo " << percentagemParaPassar_ << "%).\n";
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
            break;
        }

        if (entradaEncerrada()) {
            break;
        }
        if (i < 2) {
            if (!perguntarSimNao("Passou! Quer avançar para o próximo nível?")) {
                break;
            }
        } else {
            {
                std::ostringstream bloco;
            bloco << "Parabéns! Terminou todos os níveis.\n";
                apresentarMensagem(quiz::MessageKind::Result, bloco.str(), true);
            }
        }
    }

    return res;
}

void JogoQuiz::mostrarRanking(const vector<ResultadoJogador>& resultados) const {
    definirFaseFala(quiz::GameplaySpeechPhase::FinalRanking);
    vector<ResultadoJogador> r = resultados;

    sort(r.begin(), r.end(), [](const ResultadoJogador& a, const ResultadoJogador& b) {
        return a.pontosTotais > b.pontosTotais;
    });

    {
        std::ostringstream bloco;
    bloco << "\n=========== CLASSIFICAÇÃO DA SESSÃO ===========\n";
    for (size_t i = 0; i < r.size(); i++) {
        double perc = (r[i].perguntasTotais > 0)
            ? 100.0 * r[i].certasTotais / r[i].perguntasTotais
            : 0.0;

        bloco << (i + 1) << "º - " << r[i].nome
             << " | Pontos: " << r[i].pontosTotais
             << " | Certas: " << r[i].certasTotais << "/" << r[i].perguntasTotais
             << " (" << fixed << setprecision(1) << perc << "%)\n";
    }
    bloco << "========================================\n";
        apresentarMensagem(quiz::MessageKind::Score, bloco.str(), true);
    }
}

void JogoQuiz::menu() {
    entradaInterrompida = false;
    quiz::ConsoleModeGuard protecao(
        GetStdHandle(STD_INPUT_HANDLE)
    );
    if (gestorEntrada().selection().kind ==
        quiz::InputKind::Console) {
        if (!protecao.activate()) {
            {
                std::ostringstream bloco;
                bloco << "Erro ao configurar a consola.\n";
                apresentarMensagem(quiz::MessageKind::Error, bloco.str(), true);
            }
            return;
        }
    }
    std::string avisoMenu;
    while (true) {
        if (entradaEncerrada()) {
            anunciarEncerramentoEntrada();
            return;
        }
    {
        std::ostringstream bloco;
        definirFaseFala(quiz::GameplaySpeechPhase::MainMenu);
        bloco << avisoMenu;
        avisoMenu.clear();
        bloco << "\n=========== MENU QUIZ ===========\n";
        bloco << "1 - Jogar (1 ou mais jogadores)\n";
        bloco << "2 - Ver últimas pontuações\n";
        bloco << "3 - Ver regras\n";
        bloco << "4 - Limpar ecrã\n";
        bloco << "0 - Sair\n";
        bloco << "/menu - Repetir menu\n";
        bloco << "Opção: ";
        auto texto = bloco.str();
        apresentarMensagem(quiz::MessageKind::Menu, texto, true);
    }

        int op = 0;
        const auto leituraMenu = lerEntrada();
        if (leituraMenu.hasLine() && trim(leituraMenu.text) == "/menu") continue;
        if (entradaEncerrada() && !leituraMenu.hasLine()) {
            anunciarEncerramentoEntrada();
            return;
        }
        if (!leituraMenu.hasLine() ||
            !lerInteiro(leituraMenu.text, op)) {
            {
                std::ostringstream bloco;
                bloco << "Opção inválida.\n";
                avisoMenu = bloco.str();
            }
            continue;
        }

        if (op == 0) {
            {
                std::ostringstream bloco;
                bloco << "A sair...\n";
                apresentarMensagem(quiz::MessageKind::Information, bloco.str(), true);
            }
            return;
        }

        if (op == 2) {
            definirFaseFala(quiz::GameplaySpeechPhase::SavedScores);
            gestor_.mostrarUltimas(10);
            while (true) {
                const auto confirmacao = lerEntrada();
                if (entradaEncerrada()) return;
                if (confirmacao.hasLine() && trim(confirmacao.text).empty()) break;
                gestor_.mostrarUltimas(10);
            }
            continue;
        }

        if (op == 3) {
            definirFaseFala(quiz::GameplaySpeechPhase::Rules);
            mostrarRegras();
            while (true) {
                const auto confirmacao = lerEntrada();
                if (entradaEncerrada()) return;
                if (confirmacao.hasLine() && trim(confirmacao.text).empty()) break;
                mostrarRegras();
            }
            continue;
        }

        if (op == 4) {
            limparEcra();
            continue;
        }

        if (op != 1) {
            {
                std::ostringstream bloco;
                bloco << "Opção inválida.\n";
                avisoMenu = bloco.str();
            }
            continue;
        }

        // MULTI-JOGADORES
        definirFaseFala(quiz::GameplaySpeechPhase::PlayerIdentification);
        int numJogadores = 0;
    {
        std::ostringstream bloco;
        bloco << "Quantos jogadores? ";
        auto texto = bloco.str();
        apresentarMensagem(quiz::MessageKind::Prompt, texto, true);
    }
        while (true) {
            const auto leitura = lerEntrada();
            if (entradaEncerrada()) {
                anunciarEncerramentoEntrada();
                return;
            }
            if (leitura.hasLine() &&
                lerInteiro(leitura.text, numJogadores) &&
                numJogadores > 0) {
                break;
            }
            {
                std::ostringstream bloco;
                bloco << "Valor inválido. Introduza um número igual ou superior a 1: ";
                apresentarMensagem(quiz::MessageKind::Warning, bloco.str(), true);
            }
        }

        vector<ResultadoJogador> resultados;
        resultados.reserve(numJogadores);

        for (int j = 0; j < numJogadores; j++) {
            if (j > 0) {
                definirFaseFala(quiz::GameplaySpeechPhase::PlayerChanged, static_cast<std::uint64_t>(j + 1));
            }
            definirFaseFala(quiz::GameplaySpeechPhase::PlayerIdentification, static_cast<std::uint64_t>(j + 1));
    {
        std::ostringstream bloco;
            bloco << "\n=== Jogador " << (j + 1) << " ===\n";
            bloco << "Nome: ";
        auto texto = bloco.str();
        apresentarMensagem(quiz::MessageKind::Prompt, texto, true);
    }
            string nomeJogador;
            while (true) {
                const auto leitura = lerEntrada();
                if (entradaEncerrada()) {
                    anunciarEncerramentoEntrada();
                    return;
                }
                if (leitura.hasLine()) {
                    nomeJogador = trim(leitura.text);
                    break;
                }
                {
                    std::ostringstream bloco;
                    bloco << "Nome inválido. Tente novamente: ";
                    apresentarMensagem(quiz::MessageKind::Warning, bloco.str(), true);
                }
            }
            if (nomeJogador.empty()) nomeJogador = "Jogador";

            definirFaseFala(quiz::GameplaySpeechPhase::LevelSelection, speechPlayer);
            const auto mostrarMenuNivel = [&]() {
        std::ostringstream bloco;
            bloco << "\nEscolha o nível inicial:\n";
            bloco << "1 - Iniciante\n";
            bloco << "2 - Intermédio\n";
            bloco << "3 - Avançado\n";
            bloco << "/menu - Repetir menu\n";
            bloco << "Opção: ";
        auto texto = bloco.str();
        apresentarMensagem(quiz::MessageKind::Menu, texto, true);
    };
            mostrarMenuNivel();
            int nivelInicial = 0;
            while (true) {
                const auto leitura = lerEntrada();
                if (entradaEncerrada()) {
                    anunciarEncerramentoEntrada();
                    return;
                }
                if (leitura.hasLine() && trim(leitura.text) == "/menu") {
                    mostrarMenuNivel();
                    continue;
                }
                if (leitura.hasLine() &&
                    lerInteiro(leitura.text, nivelInicial) &&
                    nivelInicial >= 1 &&
                    nivelInicial <= 3) {
                    break;
                }
                {
                    std::ostringstream bloco;
                    bloco << "Opção inválida. Escolha 1, 2 ou 3: ";
                    apresentarMensagem(quiz::MessageKind::Warning, bloco.str(), true);
                }
            }

            auto resultado = jogarParaUmJogador(nomeJogador, nivelInicial);
            if (entradaEncerrada()) {
                anunciarEncerramentoEntrada();
                return;
            }
            resultados.push_back(resultado);
        }

        mostrarRanking(resultados);
    }
}
