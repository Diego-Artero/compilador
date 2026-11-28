#include "02_regex.h"
#include "04_afn.h"
#include "05_afd.h"

#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace linguagem_musical;

namespace {

std::size_t verificacoes = 0;
std::size_t falhas = 0;

void conferir(bool condicao, const std::string& descricao) {
    ++verificacoes;
    if (!condicao) {
        ++falhas;
        std::cerr << "FALHOU: " << descricao << '\n';
    }
}

struct Maquinas {
    Arvore arvore;
    Afn afn;
    Afd afd;
    Afd minimo;
};

Maquinas compilar(const std::string& padrao, const std::string& sigma) {
    auto leitura = analisarExpressao(padrao, sigma);
    if (!leitura.ok) throw std::runtime_error(formatarErro(padrao, leitura.erro));
    auto afn = construirThompson(leitura.arvore);
    auto afd = determinizar(afn, sigma);
    auto minimo = minimizar(afd);
    return {std::move(leitura.arvore), std::move(afn), std::move(afd), std::move(minimo)};
}

std::array<bool, 3> respostas(const Maquinas& maquinas, const std::string& cadeia) {
    return {maquinas.afn.aceita(cadeia), maquinas.afd.aceita(cadeia), maquinas.minimo.aceita(cadeia)};
}

void conferirResposta(const Maquinas& maquinas, const std::string& cadeia,
                     bool esperado, const std::string& descricao) {
    const auto obtido = respostas(maquinas, cadeia);
    constexpr std::array<const char*, 3> nomes = {"AFN", "AFD", "mínimo"};
    for (std::size_t i = 0; i < obtido.size(); ++i) {
        conferir(obtido[i] == esperado, descricao + " / " + nomes[i]);
    }
}

bool completo(const Afd& afd) {
    const auto n = afd.quantidadeDeEstados();
    if (!n || afd.inicial() >= n || afd.finais().size() != n) return false;
    std::array<bool, 256> dentro{};
    for (unsigned char c : afd.alfabeto()) dentro[c] = true;
    for (const auto& linha : afd.transicoes()) {
        for (std::size_t c = 0; c < linha.size(); ++c) {
            if (dentro[c] ? linha[c] >= n : linha[c] != kSemEstado) return false;
        }
    }
    return true;
}

void estrutura(const Maquinas& maquinas, const std::string& nome) {
    conferir(completo(maquinas.afd), nome + ": AFD completo somente em Sigma");
    conferir(completo(maquinas.minimo), nome + ": mínimo completo somente em Sigma");
    const auto repetido = minimizar(maquinas.minimo);
    conferir(repetido.quantidadeDeEstados() == maquinas.minimo.quantidadeDeEstados(),
             nome + ": contagem de estados idempotente na minimização");
}

void bateriaM4(const std::string& caminho) {
    const auto casos = lerCasos(caminho);
    conferir(casos.size() == 250, "M4: arquivo deve conter os 250 casos originais");
    std::map<std::string, Maquinas> cache;
    std::array<std::size_t, 3> acertos{};
    for (const auto& caso : casos) {
        if (!caso.erroDeLeitura.empty()) {
            conferir(false, caso.origem + ": " + caso.erroDeLeitura);
            continue;
        }
        auto encontrado = cache.find(caso.expressao);
        if (encontrado == cache.end()) {
            encontrado = cache.emplace(caso.expressao,
                compilar(caso.expressao, alfabetoCompleto())).first;
            estrutura(encontrado->second, "M4 " + caso.expressao);
        }
        const auto obtido = respostas(encontrado->second, caso.cadeia);
        for (std::size_t i = 0; i < obtido.size(); ++i) {
            if (obtido[i] == caso.esperado) ++acertos[i];
        }
        conferirResposta(encontrado->second, caso.cadeia, caso.esperado, caso.origem);
    }
    conferir(acertos == std::array<std::size_t, 3>{250, 250, 250}, "M4: nenhum veredito original alterado");
    std::cout << "M4: " << casos.size() << " casos; AFN " << acertos[0]
              << "/250; AFD " << acertos[1] << "/250; mínimo " << acertos[2] << "/250\n";
}

std::vector<std::string> enumerar(const std::string& sigma, std::size_t tamanho) {
    std::vector<std::string> cadeias{""};
    std::size_t inicio = 0;
    for (std::size_t nivel = 0; nivel < tamanho; ++nivel) {
        const auto fim = cadeias.size();
        for (std::size_t i = inicio; i < fim; ++i) {
            for (char simbolo : sigma) cadeias.push_back(cadeias[i] + simbolo);
        }
        inicio = fim;
    }
    return cadeias;
}

void exaustivo() {
    const auto maquinas = compilar("(a|b)*c", "abc");
    conferir(maquinas.afn.quantidadeDeEstados() == 10, "canônico: 10 estados AFN");
    conferir(maquinas.afn.quantidadeDeTransicoes() == 12, "canônico: 12 transições AFN");
    conferir(maquinas.afn.quantidadeDeTransicoesVazias() == 9, "canônico: 9 transições epsilon");
    conferir(maquinas.minimo.quantidadeDeEstados() == 3, "canônico: mínimo completo com 3 estados");
    estrutura(maquinas, "(a|b)*c / abc");
    const auto cadeias = enumerar("abc", 4);
    conferir(cadeias.size() == 121, "exaustivo: 1+3+9+27+81 = 121 cadeias");
    std::array<std::size_t, 3> aceitas{};
    std::size_t divergencias = 0;
    for (const auto& cadeia : cadeias) {
        // Exatamente um c no fim, precedido apenas por a ou b.
        const bool esperado = !cadeia.empty() && cadeia.back() == 'c' &&
            std::all_of(cadeia.begin(), cadeia.end() - 1, [](char c) { return c == 'a' || c == 'b'; });
        const auto obtido = respostas(maquinas, cadeia);
        bool divergiu = false;
        for (std::size_t i = 0; i < obtido.size(); ++i) {
            aceitas[i] += obtido[i] ? 1U : 0U;
            divergiu = divergiu || obtido[i] != esperado;
        }
        divergencias += divergiu ? 1U : 0U;
        conferirResposta(maquinas, cadeia, esperado, "exaustivo: '" + cadeia + "'");
    }
    conferir(aceitas == std::array<std::size_t, 3>{15, 15, 15}, "exaustivo: 1+2+4+8 = 15 aceitas por máquina");
    conferir(divergencias == 0, "exaustivo: nenhuma divergência com o predicado independente");
    std::cout << "Exaustivo (a|b)*c / Sigma=abc: " << cadeias.size()
              << " cadeias; aceitas " << aceitas[0] << '/' << aceitas[1] << '/' << aceitas[2]
              << "; " << divergencias << " divergências\n";
    std::cout << "Canônico: AFN 10 estados / 12 transições / 9 epsilon; mínimo completo 3 estados\n";
}

struct CasoManual {
    std::string padrao;
    std::string sigma;
    std::vector<std::string> aceitas;
    std::vector<std::string> recusadas;
};

void extensoes() {
    const std::vector<CasoManual> casos = {
        {"a", "ab", {"a"}, {"", "b", "aa"}},
        {"ab", "ab", {"ab"}, {"", "a", "ba"}},
        {"a|b", "abc", {"a", "b"}, {"", "c", "ab"}},
        {"(ab)*", "ab", {"", "ab", "abab"}, {"a", "aba", "ba"}},
        {"(ab)+", "ab", {"ab", "abab"}, {"", "a", "aba"}},
        {"(ab)?c", "abc", {"c", "abc"}, {"", "ab", "ababc"}},
        {"((a|b)c)", "abc", {"ac", "bc"}, {"a", "c", "abc"}},
        {"[a-c]+", "abcd", {"a", "c", "cab"}, {"", "d", "ad"}},
        {"[^ab]", "abc", {"c"}, {"", "a", "b", "cc", "d"}},
        {"[^ab]", "ab", {}, {"", "a", "b", "ab"}},
        {"[^ab]*", "ab", {""}, {"a", "ab"}},
        {".", "ab", {"a", "b"}, {"", "ab", "c"}},
        {"[aaab]", "ab", {"a", "b"}, {"", "aa"}},
        {"[-a]", "-ab", {"-", "a"}, {"", "b"}},
        {"[a\\-c]", "a-c", {"a", "-", "c"}, {"", "ac"}},
        {"a{0}", "ab", {""}, {"a", "b"}},
        {"a{2}", "ab", {"aa"}, {"", "a", "aaa"}},
        {"a{2,}", "ab", {"aa", "aaaa"}, {"", "a", "aab"}},
        {"a{1,3}", "ab", {"a", "aa", "aaa"}, {"", "aaaa", "b"}},
        {"(ab){0,2}", "ab", {"", "ab", "abab"}, {"a", "aba", "ababab"}},
        {"\\.\\*\\+\\?\\|\\(\\)", ".*+?|()", {".*+?|()"}, {"", ".*+?"}},
        {"\\\\", "\\a", {"\\"}, {"", "a"}},
        {"\\x41", "AB", {"A"}, {"", "B"}},
        {"\\n\\r\\t", "\n\r\t", {"\n\r\t"}, {"", "\n", "\t\r\n"}},
        {"(a?)*", "ab", {"", "a", "aaa"}, {"b", "ab"}}
    };
    for (const auto& caso : casos) {
        const auto maquinas = compilar(caso.padrao, caso.sigma);
        estrutura(maquinas, caso.padrao);
        for (const auto& cadeia : caso.aceitas) conferirResposta(maquinas, cadeia, true, caso.padrao + ": aceita");
        for (const auto& cadeia : caso.recusadas) conferirResposta(maquinas, cadeia, false, caso.padrao + ": recusa");
        conferirResposta(maquinas, std::string(1, '\0'), false, caso.padrao + ": NUL não é epsilon na entrada");
    }
    const auto total = compilar(".", alfabetoCompleto());
    conferirResposta(total, std::string(1, static_cast<char>(255)), true, "coringa sobre byte 255");
    conferirResposta(total, std::string("\xC3\xA9"), false, "coringa consome um byte, não dois bytes UTF-8");
    for (const std::string padrao : {"(ab)+", "(ab){2,4}"}) {
        const auto leitura = analisarExpressao(padrao, "ab");
        std::vector<std::size_t> usos(leitura.arvore.nos.size(), 0);
        for (const auto& no : leitura.arvore.nos) {
            if (no.esquerda != kSemFilho) ++usos.at(no.esquerda);
            if (no.direita != kSemFilho) ++usos.at(no.direita);
        }
        conferir(std::all_of(usos.begin(), usos.end(), [](auto n) { return n <= 1; }),
                 padrao + ": reduções fazem cópias sem compartilhar filhos");
    }
}

void folhasEAutomatos() {
    for (const auto tipo : {TipoDeNo::CadeiaVazia, TipoDeNo::LinguagemVazia}) {
        Arvore arvore{{No{tipo, '\0', kSemFilho, kSemFilho}}, 0};
        auto afn = construirThompson(arvore);
        auto afd = determinizar(afn, "ab");
        auto minimo = minimizar(afd);
        const bool epsilon = tipo == TipoDeNo::CadeiaVazia;
        Maquinas maquinas{std::move(arvore), std::move(afn), std::move(afd), std::move(minimo)};
        conferir(maquinas.afn.quantidadeDeEstados() == 2, "folha: 2 estados Thompson");
        conferir(maquinas.afn.quantidadeDeTransicoes() == (epsilon ? 1U : 0U), "folha: transições esperadas");
        conferir(maquinas.minimo.quantidadeDeEstados() == (epsilon ? 2U : 1U), "folha: mínimo completo esperado");
        conferirResposta(maquinas, "", epsilon, "folha: aceitação da cadeia vazia");
        conferirResposta(maquinas, "a", false, "folha: não aceita símbolo");
        estrutura(maquinas, epsilon ? "epsilon" : "linguagem vazia");
    }
    const auto vazia = analisarExpressao("[^ab]", "ab");
    conferir(vazia.ok && vazia.arvore.nos.at(vazia.arvore.raiz).tipo == TipoDeNo::LinguagemVazia,
             "complemento de Sigma inteiro reduz à folha linguagem vazia");
    const auto epsilon = analisarExpressao("(ab){0}", "ab");
    conferir(epsilon.ok && epsilon.arvore.nos.size() == 1 &&
                 epsilon.arvore.nos.at(epsilon.arvore.raiz).tipo == TipoDeNo::CadeiaVazia,
             "contagem zero reduz à folha epsilon sem órfãos");

    std::vector<Afd::Linha> tabela(4);
    for (auto& linha : tabela) linha.fill(kSemEstado);
    tabela[0]['a'] = 1; tabela[0]['b'] = 2;
    tabela[1]['a'] = 1; tabela[1]['b'] = 2;
    tabela[2]['a'] = 2; tabela[2]['b'] = 2;
    tabela[3]['a'] = 3; tabela[3]['b'] = 3;
    const Afd manual(tabela, {false, true, false, true}, 0, "ab");
    const auto minimo = minimizar(manual);
    conferir(minimo.quantidadeDeEstados() == 3 && completo(minimo),
             "minimização remove estado final inalcançável e preserva completude");
    conferir(minimo.aceita("aaa") && !minimo.aceita("") && !minimo.aceita("aab") &&
                 !minimo.aceita("c"), "AFD manual reconhece a+ e rejeita fora de Sigma");
}

void diagnosticos() {
    struct Invalido { std::string padrao; std::string sigma; std::size_t posicao; std::string trecho; };
    const std::vector<Invalido> casos = {
        {"", "ab", 0, "vazia"}, {"|a", "ab", 0, "alternativa vazia"},
        {"a|", "ab", 2, "fim inesperado"}, {"()", "ab", 1, "alternativa vazia"},
        {"(a", "ab", 2, "grupo não fechado"}, {"a)", "ab", 1, "inesperado"},
        {"*a", "ab", 0, "sem operando"}, {"a**", "ab", 2, "sem operando"},
        {"[ab", "ab", 3, "não fechada"}, {"[]", "ab", 0, "vazia"},
        {"[b-a]", "ab", 1, "invertido"}, {"a{,2}", "ab", 2, "número esperado"},
        {"a{3,2}", "ab", 1, "limites invertidos"}, {"a{2", "ab", 3, "não fechado"},
        {"\\", "ab", 0, "escape incompleto"}, {"\\q", "ab", 0, "escape desconhecido"},
        {"\\x4", "ab", 0, "dois dígitos"}, {"\\x4G", "ab", 3, "hexadecimal inválido"},
        {"\\x00", "ab", 0, "nulo"}, {"c", "ab", 0, "fora do alfabeto"},
        {"a\\x63", "ab", 1, "fora do alfabeto"}, {"[ac]", "ab", 2, "fora do alfabeto"},
        {"[a-c]", "ac", 1, "fora do alfabeto"}, {"[^c]", "ab", 2, "fora do alfabeto"},
        {"(?=a)", "ab", 1, "sem operando"}, {"(a)\\1", "ab", 3, "escape desconhecido"}
    };
    for (const auto& caso : casos) {
        const auto leitura = analisarExpressao(caso.padrao, caso.sigma);
        conferir(!leitura.ok && leitura.erro.posicao == caso.posicao &&
                     leitura.erro.mensagem.find(caso.trecho) != std::string::npos,
                 "diagnóstico com posição exata: '" + caso.padrao + "'");
    }
    const std::vector<std::pair<std::string, std::size_t>> alfabetos = {
        {"", 0}, {"aba", 2}, {std::string("a\0b", 3), 1}
    };
    for (const auto& [sigma, posicao] : alfabetos) {
        try {
            analisarExpressao("a", sigma);
            conferir(false, "Sigma inválido deve falhar");
        } catch (const ErroDeAlfabeto& erro) {
            conferir(erro.posicao == posicao, "posição exata em Sigma inválido");
        }
    }
    const auto fora = construirThompson(analisarExpressao("c", "c").arvore);
    try {
        determinizar(fora, "ab");
        conferir(false, "determinização deve recusar símbolo AFN fora de Sigma");
    } catch (const std::invalid_argument&) {
        conferir(true, "determinização recusa símbolo AFN fora de Sigma");
    }
    const std::vector<Arvore> malformadas = {
        {}, {{No{TipoDeNo::Simbolo, '\0', kSemFilho, kSemFilho}}, 0},
        {{No{TipoDeNo::Fecho, '\0', 0, kSemFilho}}, 0},
        {{No{TipoDeNo::Concatenacao, '\0', 7, 8}}, 0}
    };
    for (const auto& arvore : malformadas) {
        try {
            construirThompson(arvore);
            conferir(false, "Thompson deve recusar árvore malformada");
        } catch (const std::invalid_argument&) {
            conferir(true, "Thompson recusa árvore malformada");
        }
    }
}

void limites() {
    const auto limite = analisarExpressao("a{1000}", "a");
    conferir(limite.ok && limite.arvore.nos.size() == 1999, "repetição 1000 aceita e reduzida");
    const auto excesso = analisarExpressao("a{1001}", "a");
    conferir(!excesso.ok && excesso.erro.posicao == 2 && excesso.erro.mensagem.find("1000") != std::string::npos,
             "repetição 1001 recusada com posição");
    const auto grupos = analisarExpressao(std::string(500, '(') + "a" + std::string(500, ')'), "a");
    conferir(grupos.ok && grupos.arvore.nos.size() == 1, "500 grupos aceitos sem nós extras");
    const auto aninhado = analisarExpressao(std::string(501, '(') + "a" + std::string(501, ')'), "a");
    conferir(!aninhado.ok && aninhado.erro.posicao == 500, "501 grupos recusados antes de exceder pilha");
    const auto expansao = analisarExpressao("(a{1000}){1000}", "a");
    conferir(!expansao.ok && expansao.erro.mensagem.find("1000000") != std::string::npos,
             "limite de 1000000 nós interrompe expansão");
    const auto leitura = analisarExpressao("(a|b)*a(a|b){12}", "ab");
    conferir(leitura.ok, "padrão do limite DFA tem leitura válida");
    const auto afn = construirThompson(leitura.arvore);
    try {
        determinizar(afn, "ab");
        conferir(false, "previsão de 8193 subconjuntos deve exceder teto 4096");
    } catch (const std::length_error& erro) {
        conferir(std::string(erro.what()).find("4096") != std::string::npos,
                 "determinização interrompida exatamente pelo teto de estados");
    }
    std::cout << "Limites: repetição, profundidade, nós e teto AFD verificados\n";
}

void crescimento() {
    const auto maquinas = compilar("(a|b)*a(a|b){7}", "ab");
    conferir(maquinas.afn.quantidadeDeEstados() == 52, "crescimento: previsão AFN 52");
    conferir(maquinas.afd.quantidadeDeEstados() == 257, "crescimento: previsão AFD 257");
    conferir(maquinas.minimo.quantidadeDeEstados() == 256, "crescimento: previsão mínimo 256");
    estrutura(maquinas, "crescimento");
    conferirResposta(maquinas, "", false, "crescimento: palavra curta");
    conferirResposta(maquinas, "abbbbbbb", true, "crescimento: a na oitava posição a partir do fim");
    conferirResposta(maquinas, "bbbbbbbb", false, "crescimento: b na oitava posição a partir do fim");
    conferirResposta(maquinas, "abbaabbbbbbb", true, "crescimento: prefixo não altera sufixo decisivo");
    std::cout << "Crescimento (a|b)*a(a|b){7}: AFN " << maquinas.afn.quantidadeDeEstados()
              << "; AFD " << maquinas.afd.quantidadeDeEstados()
              << "; mínimo " << maquinas.minimo.quantidadeDeEstados()
              << " (previsão 52/257/256)\n";
}

void secao(const std::string& nome, const std::function<void()>& executar) {
    try {
        executar();
    } catch (const std::exception& erro) {
        conferir(false, nome + ": exceção inesperada: " + erro.what());
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "uso: salmus_testes [tests/casos_afn.txt]\n";
        return 2;
    }
    const std::string caminho = argc == 2 ? argv[1] : "tests/casos_afn.txt";
    secao("M4", [&] { bateriaM4(caminho); });
    secao("exaustivo", exaustivo);
    secao("extensões", extensoes);
    secao("núcleo", folhasEAutomatos);
    secao("diagnósticos", diagnosticos);
    secao("crescimento", crescimento);
    secao("limites", limites);
    std::cout << "TOTAL: " << verificacoes << " verificações; " << falhas << " falhas\n";
    return falhas == 0 ? 0 : 1;
}
