#ifndef LINGUAGEM_MUSICAL_05_AFD_H
#define LINGUAGEM_MUSICAL_05_AFD_H

#include <array>
#include <cstddef>
#include <string>
#include <vector>
#include "04_afn.h"

namespace linguagem_musical {

inline constexpr Estado kSemEstado = static_cast<Estado>(-1);
inline constexpr std::size_t kMaxEstadosAfd = 4096;

class Afd {
public:
    using Linha = std::array<Estado, 256>;

    Afd() = default;
    Afd(std::vector<Linha> transicoes, std::vector<bool> finais, Estado inicial);
    Afd(std::vector<Linha> transicoes, std::vector<bool> finais, Estado inicial,
        const std::string& alfabeto);

    bool aceita(const std::string& cadeia) const;
    std::size_t quantidadeDeEstados() const { return transicoes_.size(); }
    Estado inicial() const { return inicial_; }
    const std::string& alfabeto() const { return alfabeto_; }
    const std::vector<Linha>& transicoes() const { return transicoes_; }
    const std::vector<bool>& finais() const { return finais_; }

private:
    std::vector<Linha> transicoes_;
    std::vector<bool> finais_;
    std::string alfabeto_ = alfabetoCompleto();
    Estado inicial_ = 0;
};

Afd determinizar(const Afn& afn, const std::string& alfabeto);
Afd determinizar(const Afn& afn);
Afd minimizar(const Afd& afd);
Afd compilarPadrao(const std::string& padrao, const std::string& alfabeto);
Afd compilarPadrao(const std::string& padrao);

}

#endif
