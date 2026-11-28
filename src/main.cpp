#include "02_regex.h"
#include "04_afn.h"
#include "05_afd.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace linguagem_musical;

namespace {

std::string citar(const std::string& texto) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : texto) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 32 || c > 126)
                    out << "\\x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned>(c);
                else out << static_cast<char>(c);
        }
    }
    out << '"';
    return out.str();
}

bool lerLinha(const char* titulo, std::string& texto) {
    std::cout << titulo << std::flush;
    if (!std::getline(std::cin, texto)) return false;
    if (!texto.empty() && texto.back() == '\r') texto.pop_back();
    return true;
}

void ajuda(std::ostream& out) {
    out << "Uso: salmus --alfabeto ALFABETO PADRAO CADEIA [CADEIA ...]\n"
        << "Exemplo: salmus --alfabeto abc \"(a|b)*c\" ababac abab\n"
        << "Sem argumentos: informe alfabeto, padrao e cadeia, uma linha por vez.\n"
        << "A cadeia pode ser vazia; o alfabeto deve ser explicito e sem repeticoes.\n";
}

int executar(int argc, char** argv) {
    std::string alfabeto, padrao;
    std::vector<std::string> cadeias;
    if (argc == 1) {
        std::string cadeia;
        if (!lerLinha("Alfabeto: ", alfabeto) || !lerLinha("Padrao: ", padrao) ||
            !lerLinha("Cadeia: ", cadeia)) {
            std::cerr << "Erro: entrada incompleta; esperadas tres linhas.\n";
            return 1;
        }
        cadeias.push_back(cadeia);
    } else if (argc == 2 && std::string(argv[1]) == "--help") {
        ajuda(std::cout);
        return 0;
    } else {
        if (argc < 5 || std::string(argv[1]) != "--alfabeto") {
            ajuda(std::cerr);
            return 1;
        }
        alfabeto = argv[2];
        padrao = argv[3];
        for (int i = 4; i < argc; ++i) cadeias.emplace_back(argv[i]);
    }

    try {
        validarAlfabeto(alfabeto);
    } catch (const ErroDeAlfabeto& erro) {
        std::cerr << "Erro no alfabeto na posicao " << erro.posicao + 1
                  << ": " << erro.what() << '\n';
        return 1;
    }
    const auto leitura = analisarExpressao(padrao, alfabeto);
    if (!leitura.ok) {
        std::cerr << "Erro no padrao na posicao " << leitura.erro.posicao + 1
                  << ": " << leitura.erro.mensagem << '\n'
                  << "Padrao: " << citar(padrao) << '\n';
        return 1;
    }
    const auto afn = construirThompson(leitura.arvore);
    const auto afd = determinizar(afn, alfabeto);
    const auto minimo = minimizar(afd);
    std::cout << "Padrao: " << citar(padrao) << '\n'
              << "Alfabeto: " << citar(alfabeto) << '\n'
              << "AFN: " << afn.quantidadeDeEstados() << " estados, "
              << afn.quantidadeDeTransicoes() << " transicoes, "
              << afn.quantidadeDeTransicoesVazias() << " transicoes vazias\n"
              << "AFD: " << afd.quantidadeDeEstados() << " estados\n"
              << "AFD minimo: " << minimo.quantidadeDeEstados() << " estados\n";

    int codigo = 0;
    for (const auto& cadeia : cadeias) {
        const auto fora = cadeia.find_first_not_of(alfabeto);
        if (fora != std::string::npos) {
            std::cout << "Cadeia " << citar(cadeia) << ": RECUSA (fora do alfabeto)\n";
            std::cerr << "Aviso: cadeia " << citar(cadeia) << " recusada: simbolo "
                      << citar(cadeia.substr(fora, 1)) << " fora do alfabeto na posicao "
                      << fora + 1 << ".\n";
            codigo = 1;
        } else {
            std::cout << "Cadeia " << citar(cadeia) << ": "
                      << (minimo.aceita(cadeia) ? "ACEITA" : "RECUSA") << '\n';
        }
    }
    return codigo;
}

}

int main(int argc, char** argv) {
    try {
        const int codigo = executar(argc, argv);
        std::cout.flush();
        if (!std::cout) {
            std::cerr << "Erro: falha ao escrever a saida.\n";
            return 1;
        }
        return codigo;
    } catch (const std::exception& erro) {
        std::cerr << "Erro na construcao dos automatos: " << erro.what() << '\n';
        return 1;
    }
}
