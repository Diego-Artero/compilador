#ifndef LINGUAGEM_MUSICAL_02_REGEX_H
#define LINGUAGEM_MUSICAL_02_REGEX_H

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace linguagem_musical {

inline constexpr std::size_t kSemFilho = static_cast<std::size_t>(-1);

enum class TipoDeNo {
    Simbolo,
    CadeiaVazia,
    LinguagemVazia,
    Concatenacao,
    Alternancia,
    Fecho,
};

struct No {
    TipoDeNo tipo = TipoDeNo::CadeiaVazia;
    char simbolo = '\0';
    std::size_t esquerda = kSemFilho;
    std::size_t direita = kSemFilho;
};

struct Arvore {
    std::vector<No> nos;
    std::size_t raiz = kSemFilho;
    bool vazia() const;
};

struct ErroDeSintaxe {
    std::size_t posicao = 0;
    std::string mensagem;
};

struct Resultado {
    bool ok = false;
    Arvore arvore;
    ErroDeSintaxe erro;
};

struct ErroDeAlfabeto : std::invalid_argument {
    std::size_t posicao;
    ErroDeAlfabeto(std::size_t indice, const std::string& mensagem)
        : std::invalid_argument(mensagem), posicao(indice) {}
};

// As posições são índices de bytes a partir de zero. NUL é reservado a epsilon.
const std::string& alfabetoCompleto();
void validarAlfabeto(const std::string& alfabeto);
Resultado analisarExpressao(const std::string& expressao, const std::string& alfabeto);
Resultado analisarExpressao(const std::string& expressao);
std::string formatarArvore(const Arvore& arvore);
std::string formatarErro(const std::string& expressao, const ErroDeSintaxe& erro);
std::size_t tamanho(const Arvore& arvore);

}

#endif
