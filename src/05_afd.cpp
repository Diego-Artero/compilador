#include "05_afd.h"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <map>
#include <stdexcept>
#include <utility>

namespace linguagem_musical {

namespace {
constexpr std::size_t kMaxMembros = 1000000;
constexpr std::size_t kMaxTrabalho = 64000000;

Afd maquinaVazia(const std::string& sigma) {
    Afd::Linha linha;
    linha.fill(kSemEstado);
    for (unsigned char c : sigma) linha[c] = 0;
    return Afd({linha}, {false}, 0, sigma);
}
}

Afd::Afd(std::vector<Linha> transicoes, std::vector<bool> finais, Estado inicial)
    : Afd(std::move(transicoes), std::move(finais), inicial, alfabetoCompleto()) {}

Afd::Afd(std::vector<Linha> transicoes, std::vector<bool> finais, Estado inicial,
         const std::string& sigma)
    : transicoes_(std::move(transicoes)), finais_(std::move(finais)),
      alfabeto_(sigma), inicial_(inicial) {
    validarAlfabeto(alfabeto_);
    const auto n = transicoes_.size();
    if (n == 0 || n != finais_.size() || inicial_ >= n) {
        throw std::invalid_argument("AFD sem estrutura válida");
    }
    if (n > kMaxEstadosAfd) throw std::length_error("AFD excede 4096 estados");
    std::array<bool, 256> pertence{};
    for (unsigned char c : alfabeto_) pertence[c] = true;
    for (auto& linha : transicoes_) {
        for (unsigned c = 0; c <= 255; ++c) {
            if (!pertence[c]) linha[c] = kSemEstado;
            else if (linha[c] >= n) throw std::invalid_argument("AFD tem transição inválida");
        }
    }
}

bool Afd::aceita(const std::string& cadeia) const {
    if (transicoes_.empty()) return false;
    Estado estado = inicial_;
    for (unsigned char c : cadeia) {
        estado = transicoes_[estado][c];
        if (estado == kSemEstado) return false;
    }
    return finais_[estado];
}

Afd determinizar(const Afn& afn) {
    return determinizar(afn, alfabetoCompleto());
}

Afd determinizar(const Afn& afn, const std::string& sigma) {
    validarAlfabeto(sigma);
    if (afn.quantidadeDeEstados() == 0) return maquinaVazia(sigma);
    std::array<bool, 256> pertence{};
    for (unsigned char c : sigma) pertence[c] = true;
    std::vector<std::uint32_t> marcas(afn.quantidadeDeEstados(), 0);
    std::uint32_t geracao = 0;
    std::size_t trabalho = 0;
    auto contabilizar = [&] {
        if (++trabalho > kMaxTrabalho) {
            throw std::length_error("determinização excede 64000000 visitas a transições");
        }
    };
    for (Estado e = 0; e < afn.quantidadeDeEstados(); ++e) {
        for (const auto& t : afn.transicoes(e)) {
            contabilizar();
            if (t.simbolo != kEpsilon && !pertence[static_cast<unsigned char>(t.simbolo)]) {
                throw std::invalid_argument("símbolo do AFN fora do alfabeto");
            }
        }
    }
    auto fecho = [&](const std::vector<Estado>& sementes) {
        ++geracao;
        std::vector<Estado> resultado;
        for (Estado e : sementes) {
            if (marcas[e] != geracao) {
                marcas[e] = geracao;
                resultado.push_back(e);
            }
        }
        for (std::size_t i = 0; i < resultado.size(); ++i) {
            for (const auto& transicao : afn.transicoes(resultado[i])) {
                contabilizar();
                if (transicao.simbolo == kEpsilon && marcas[transicao.destino] != geracao) {
                    marcas[transicao.destino] = geracao;
                    resultado.push_back(transicao.destino);
                }
            }
        }
        std::sort(resultado.begin(), resultado.end());
        return resultado;
    };

    std::map<std::vector<Estado>, Estado> indices;
    std::vector<std::vector<Estado>> conjuntos;
    std::vector<Afd::Linha> tabela;
    std::vector<bool> finais;
    std::size_t membros = 0;
    auto registrar = [&](const std::vector<Estado>& conjunto) {
        const auto existente = indices.find(conjunto);
        if (existente != indices.end()) return existente->second;
        if (conjuntos.size() >= kMaxEstadosAfd) {
            throw std::length_error("determinização excede 4096 estados");
        }
        if (conjunto.size() > kMaxMembros - membros) {
            throw std::length_error("determinização excede 1000000 membros de subconjuntos");
        }
        membros += conjunto.size();
        const Estado novo = conjuntos.size();
        indices.emplace(conjunto, novo);
        conjuntos.push_back(conjunto);
        Afd::Linha linha;
        linha.fill(kSemEstado);
        tabela.push_back(linha);
        finais.push_back(std::binary_search(conjunto.begin(), conjunto.end(), afn.aceitacao()));
        return novo;
    };
    // Muitos subconjuntos repetem os mesmos movimentos; o fecho é imutável.
    std::map<std::vector<Estado>, Estado> destinosConhecidos;
    std::size_t membrosCache = 0;
    auto obterDestino = [&](std::vector<Estado> sementes) {
        std::sort(sementes.begin(), sementes.end());
        sementes.erase(std::unique(sementes.begin(), sementes.end()), sementes.end());
        const auto conhecido = destinosConhecidos.find(sementes);
        if (conhecido != destinosConhecidos.end()) return conhecido->second;
        const Estado destino = registrar(fecho(sementes));
        if (destinosConhecidos.size() < 16384 && sementes.size() <= 262144 - membrosCache) {
            membrosCache += sementes.size();
            destinosConhecidos.emplace(std::move(sementes), destino);
        }
        return destino;
    };
    obterDestino({afn.inicial()});
    for (Estado origem = 0; origem < conjuntos.size(); ++origem) {
        std::array<std::vector<Estado>, 256> movimentos;
        for (Estado e : conjuntos[origem]) {
            for (const auto& t : afn.transicoes(e)) {
                contabilizar();
                if (t.simbolo != kEpsilon) {
                    movimentos[static_cast<unsigned char>(t.simbolo)].push_back(t.destino);
                }
            }
        }
        for (unsigned char c : sigma) {
            const Estado destino = obterDestino(std::move(movimentos[c]));
            tabela[origem][c] = destino;
        }
    }
    return Afd(std::move(tabela), std::move(finais), 0, sigma);
}

Afd minimizar(const Afd& afd) {
    const auto& sigma = afd.alfabeto();
    if (afd.quantidadeDeEstados() == 0) return maquinaVazia(sigma);
    const auto& tabelaOriginal = afd.transicoes();
    std::vector<Estado> alcancaveis{afd.inicial()};
    std::vector<Estado> indice(tabelaOriginal.size(), kSemEstado);
    indice[afd.inicial()] = 0;
    for (std::size_t i = 0; i < alcancaveis.size(); ++i) {
        for (unsigned char c : sigma) {
            const Estado destino = tabelaOriginal[alcancaveis[i]][c];
            if (indice[destino] == kSemEstado) {
                indice[destino] = alcancaveis.size();
                alcancaveis.push_back(destino);
            }
        }
    }
    const auto n = alcancaveis.size();
    std::vector<Afd::Linha> tabela(n);
    std::vector<bool> finais(n);
    for (Estado e = 0; e < n; ++e) {
        tabela[e].fill(kSemEstado);
        finais[e] = afd.finais()[alcancaveis[e]];
        for (unsigned char c : sigma) {
            tabela[e][c] = indice[tabelaOriginal[alcancaveis[e]][c]];
        }
    }

    // Colunas idênticas do alfabeto podem compartilhar uma etapa de refinamento.
    std::map<std::vector<Estado>, std::size_t> colunas;
    std::vector<unsigned> simbolos;
    for (unsigned char c : sigma) {
        std::vector<Estado> coluna;
        coluna.reserve(n);
        for (const auto& linha : tabela) coluna.push_back(linha[c]);
        if (colunas.emplace(std::move(coluna), simbolos.size()).second) simbolos.push_back(c);
    }
    const auto k = simbolos.size();
    std::vector<std::vector<std::vector<Estado>>> anteriores(
        k, std::vector<std::vector<Estado>>(n));
    for (std::size_t c = 0; c < k; ++c) {
        for (Estado e = 0; e < n; ++e) anteriores[c][tabela[e][simbolos[c]]].push_back(e);
    }

    std::vector<Estado> aceitam, recusam;
    for (Estado e = 0; e < n; ++e) (finais[e] ? aceitam : recusam).push_back(e);
    std::vector<std::vector<Estado>> blocos;
    if (!aceitam.empty()) blocos.push_back(std::move(aceitam));
    if (!recusam.empty()) blocos.push_back(std::move(recusam));
    std::vector<std::size_t> blocoDe(n);
    for (std::size_t b = 0; b < blocos.size(); ++b) {
        for (Estado e : blocos[b]) blocoDe[e] = b;
    }
    std::deque<std::pair<std::size_t, std::size_t>> fila;
    std::vector<std::vector<bool>> naFila(n, std::vector<bool>(k, false));
    auto enfileirar = [&](std::size_t b, std::size_t c) {
        if (!naFila[b][c]) {
            naFila[b][c] = true;
            fila.emplace_back(b, c);
        }
    };
    std::size_t menor = 0;
    if (blocos.size() == 2 && blocos[1].size() < blocos[0].size()) menor = 1;
    for (std::size_t c = 0; c < k; ++c) enfileirar(menor, c);

    std::vector<std::uint32_t> marca(n, 0);
    std::vector<std::size_t> contagem(n, 0);
    std::uint32_t geracao = 0;
    while (!fila.empty()) {
        const auto [divisor, simbolo] = fila.front();
        fila.pop_front();
        naFila[divisor][simbolo] = false;
        ++geracao;
        std::vector<std::size_t> afetados;
        for (Estado destino : blocos[divisor]) {
            for (Estado e : anteriores[simbolo][destino]) {
                if (marca[e] == geracao) continue;
                marca[e] = geracao;
                const auto b = blocoDe[e];
                if (contagem[b]++ == 0) afetados.push_back(b);
            }
        }
        for (std::size_t b : afetados) {
            const auto dentro = contagem[b];
            contagem[b] = 0;
            if (dentro == blocos[b].size()) continue;
            std::vector<Estado> parte1, parte2;
            parte1.reserve(dentro);
            parte2.reserve(blocos[b].size() - dentro);
            for (Estado e : blocos[b]) {
                (marca[e] == geracao ? parte1 : parte2).push_back(e);
            }
            if (parte1.size() < parte2.size()) std::swap(parte1, parte2);
            blocos[b] = std::move(parte1);
            const auto novo = blocos.size();
            blocos.push_back(std::move(parte2));
            for (Estado e : blocos[novo]) blocoDe[e] = novo;
            // Se b já estava na fila, as duas partes ficam; senão basta a menor.
            for (std::size_t c = 0; c < k; ++c) enfileirar(novo, c);
        }
    }

    // A numeração BFS torna a representação estável entre execuções.
    std::vector<std::size_t> ordem{blocoDe[0]};
    std::vector<Estado> numero(blocos.size(), kSemEstado);
    numero[ordem[0]] = 0;
    for (std::size_t i = 0; i < ordem.size(); ++i) {
        const Estado representante = blocos[ordem[i]].front();
        for (unsigned char c : sigma) {
            const auto destino = blocoDe[tabela[representante][c]];
            if (numero[destino] == kSemEstado) {
                numero[destino] = ordem.size();
                ordem.push_back(destino);
            }
        }
    }
    std::vector<Afd::Linha> reduzida(ordem.size());
    std::vector<bool> finaisReduzidos(ordem.size());
    for (Estado e = 0; e < ordem.size(); ++e) {
        const Estado representante = blocos[ordem[e]].front();
        reduzida[e].fill(kSemEstado);
        finaisReduzidos[e] = finais[representante];
        for (unsigned char c : sigma) {
            reduzida[e][c] = numero[blocoDe[tabela[representante][c]]];
        }
    }
    return Afd(std::move(reduzida), std::move(finaisReduzidos), 0, sigma);
}

Afd compilarPadrao(const std::string& padrao, const std::string& sigma) {
    const auto leitura = analisarExpressao(padrao, sigma);
    if (!leitura.ok) throw std::invalid_argument(formatarErro(padrao, leitura.erro));
    return minimizar(determinizar(construirThompson(leitura.arvore), sigma));
}

Afd compilarPadrao(const std::string& padrao) {
    return compilarPadrao(padrao, alfabetoCompleto());
}

}  // namespace linguagem_musical
