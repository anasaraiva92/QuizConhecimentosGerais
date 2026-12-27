#include "ConsoleEncodingGuard.h"
#include <iostream>
#include "Quiz.h"
#include <string>

int main(int argc, char* argv[]) {
    bool acessivel = true;
    if (argc > 2) {
        std::cerr << "Argumentos invalidos.\n";
        return 2;
    }
    if (argc == 2) {
        const std::string argumento = argv[1];
        if (argumento == "--acessivel") {
            acessivel = true;
        } else if (argumento == "--visual") {
            acessivel = false;
        } else if (
            argumento == "--ajuda" ||
            argumento == "--help"
        ) {
            std::cout
                << "Quiz de Conhecimentos Gerais\n"
                << "--acessivel: modo acessivel predefinido.\n"
                << "--visual: modo tradicional.\n"
                << "--ajuda: mostrar esta ajuda.\n";
            return 0;
        } else {
            std::cerr << "Argumento invalido. Use --ajuda.\n";
            return 2;
        }
    }
    configurarModoConsolaAcessivel(acessivel);
    quiz::ConsoleEncodingGuard encodingGuard;
    DWORD outputMode = 0;
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(output, &outputMode)) {
        if (!encodingGuard.activate()) {
            std::cerr << "Aviso: não foi possível configurar UTF-8.\n";
        }
    }
    // 60% de acertos para passar de nivel (12/20)
    JogoQuiz jogo("pontuacoes.txt", 60.0);
    std::cout << (
        acessivel
            ? "Modo acessivel ativo.\n"
            : "Modo visual ativo.\n"
    ) << std::flush;
    jogo.menu();
    return 0;
}
