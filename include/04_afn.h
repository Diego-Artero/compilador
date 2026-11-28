#ifndef LINGUAGEM_MUSICAL_04_AFN_H
#define LINGUAGEM_MUSICAL_04_AFN_H

#include <cstddef>
#include <string>
#include <vector>
#include "02_regex.h"

namespace linguagem_musical {

using Estado = std::size_t;
inline constexpr char kEpsilon = '\0';

struct TransicaoAfn {
    char simbolo = kEpsilon;
    Estado destino = 0;
};

struct Bloco {
    Estado entrada = 0;
    Estado saida = 0;
};

struct PassoDaSimulacao {
    char simboloLido = '\0';
    std::vector<Estado> ativos;
};

struct Simulacao {
    bool aceitou = false;
    std::vector<PassoDaSimulacao> passos;
    std::size_t maiorConjuntoAtivo = 0;
};

class Afn {
public:
    Estado novoEstado();
    void adicionarTransicao(Estado origem, char simbolo, Estado destino);
    void definirInicial(Estado estado);
    void definirAceitacao(Estado estado);
    std::size_t quantidadeDeEstados() const;
    std::size_t quantidadeDeTransicoes() const;
    std::size_t quantidadeDeTransicoesVazias() const;
    Estado inicial() const { return inicial_; }
    Estado aceitacao() const { return aceitacao_; }
    const std::vector<TransicaoAfn>& transicoes(Estado estado) const;
    std::vector<Estado> fechoVazio(const std::vector<Estado>& conjunto) const;
    bool aceita(const std::string& cadeia) const;
    Simulacao simular(const std::string& cadeia) const;
    std::string formatarSimulacao(const std::string& cadeia, const Simulacao& simulacao) const;

private:
    void expandirFecho(std::vector<Estado>& conjunto,
                       std::vector<std::size_t>& marca, std::size_t geracao) const;
    bool executar(const std::string& cadeia, Simulacao* traco) const;
    std::vector<std::vector<TransicaoAfn>> transicoes_;
    Estado inicial_ = 0;
    Estado aceitacao_ = 0;
};

// Thompson usa exatamente os três operadores e as três folhas do núcleo.
Afn construirThompson(const Arvore& arvore);

struct CasoDeTeste {
    std::string expressao;
    std::string cadeia;
    bool esperado = false;
    std::string origem;
    std::string erroDeLeitura;
};

struct ResultadoDaBateria {
    std::size_t total = 0;
    std::size_t passaram = 0;
    std::vector<std::string> falhas;
};

// Formato legado: padrão<TAB>cadeia<TAB>aceita|recusa; linhas inválidas falham.
std::vector<CasoDeTeste> lerCasos(const std::string& caminho);
ResultadoDaBateria rodarBateria(const std::vector<CasoDeTeste>& casos);

}

#endif
