# Salmus — projeto final de linguagens formais e autômatos

Reconhecedor de padrões em **C++17**, integrado de ponta a ponta:

**texto do padrão → árvore do núcleo → AFN de Thompson → AFD completo → AFD mínimo → aceitação da cadeia.**

Cada etapa recebe a saída real da anterior. O programa imprime as quantidades de estados das três máquinas e responde `ACEITA` ou `RECUSA` para cada cadeia. Não há biblioteca de expressões regulares, gerador de analisadores, framework de testes ou dependência de Python no projeto.

## Compilar e rodar todos os testes

É necessário um compilador C++17. Os fontes usam exclusivamente a biblioteca padrão e não dependem de APIs de sistema operacional. CMake 3.16 ou posterior pode selecionar GCC, Clang ou MSVC sem modificar os fontes.

### Com CMake

Execute na raiz deste repositório:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake -E chdir build ctest -C Release --output-on-failure
```

CTest executa a bateria central e três chamadas da interface: exemplo de referência, padrão malformado e cadeia fora do alfabeto. Os dois últimos casos devem retornar erro, e o teste verifica esse retorno.

Em Linux/macOS com gerador de configuração única, o programa fica em `build/salmus`. No Windows com Visual Studio, fica em `build/Release/salmus.exe`; os testes são executados pelo mesmo comando CTest acima.

### Diretamente com GCC, sem CMake

Estes comandos foram efetivamente executados. Na raiz do repositório:

```text
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/02_regex.cpp src/04_afn.cpp src/05_afd.cpp src/main.cpp -o salmus
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/02_regex.cpp src/04_afn.cpp src/05_afd.cpp tests/testes.cpp -o salmus_testes
./salmus_testes tests/casos_afn.txt
```

Os mesmos fontes podem ser compilados com Clang substituindo `g++` por `clang++`. No Windows com GCC/MinGW, execute os binários produzidos como `.\salmus.exe` e `.\salmus_testes.exe`. Para GCC, Clang e MSVC, o caminho CMake também está disponível.

## Exemplo completo: padrão, cadeias, comando e saída

- Alfabeto: `{a, b, c}`.
- Padrão: `(a|b)*c`.
- Cadeias: `ababac` e `abab`.

Depois da compilação direta:

```text
./salmus --alfabeto abc "(a|b)*c" ababac abab
```

Saída real:

```text
Padrao: "(a|b)*c"
Alfabeto: "abc"
AFN: 10 estados, 12 transicoes, 9 transicoes vazias
AFD: 5 estados
AFD minimo: 3 estados
Cadeia "ababac": ACEITA
Cadeia "abab": RECUSA
```

Depois de compilar com CMake, substitua `./salmus` por `./build/salmus` ou `.\build\Release\salmus.exe`, conforme o caminho do executável indicado acima.

### Entrada e diagnóstico

Uso:

```text
salmus --alfabeto ALFABETO PADRAO CADEIA [CADEIA ...]
```

O alfabeto é explícito: `abc` significa os três bytes `a`, `b` e `c`. Ele não pode ser vazio, conter símbolos repetidos ou conter NUL. Os argumentos de padrão devem ficar entre aspas para que o terminal não interprete `|`, `*` ou parênteses.

Sem argumentos, o programa pede três linhas: alfabeto, padrão e cadeia. Uma linha vazia na terceira entrada representa a cadeia vazia e evita diferenças de tratamento de argumentos vazios entre terminais.

Exemplo de padrão malformado:

```text
./salmus --alfabeto ab "(a|b" a
```

O diagnóstico começa com `Erro no padrao na posicao 5`, indicando o fim em que faltou `)`. Posições da interface começam em 1 e contam bytes; as APIs internas usam índices iniciados em 0.

Exemplo de símbolo fora do alfabeto:

```text
./salmus --alfabeto abc "(a|b)*c" abdx
```

A cadeia é recusada com aviso sobre `d`, na posição 3. O programa termina de forma controlada. A saída normal vai para `stdout`; diagnósticos vão para `stderr`. Código `0` significa processamento válido, inclusive uma recusa dentro de Σ; código `1` indica entrada inválida, limite ou erro de execução. Se forem fornecidas várias cadeias, uma cadeia fora de Σ não impede a análise das seguintes, mas o retorno final será 1.

## Onde está cada peça

| Peça | Arquivo e função |
| --- | --- |
| Leitura do padrão e reduções ao núcleo | `src/02_regex.cpp`, `analisarExpressao` |
| Tipos da árvore e do alfabeto | `include/02_regex.h` |
| Construção de Thompson | `src/04_afn.cpp`, `construirThompson` |
| Simulação do AFN e fecho ε | `src/04_afn.cpp`, `Afn::aceita`, `Afn::simular` e `Afn::fechoVazio` |
| Determinização | `src/05_afd.cpp`, `determinizar` |
| Minimização | `src/05_afd.cpp`, `minimizar` |
| Integração e aviso de símbolo fora de Σ | `src/main.cpp` |
| Bateria manual do módulo 4 | `tests/casos_afn.txt` |
| Comparação das três máquinas e demais testes | `tests/testes.cpp` |
| Especificação atualizada do módulo 2 | [docs/especificacao.md](docs/especificacao.md) |
| Decisões, alternativas descartadas e origem do código | [docs/decisoes.md](docs/decisoes.md) |
| Previsão e resultado do crescimento | [docs/crescimento.md](docs/crescimento.md) |
| Casos de revisão e pendência do teste humano | [docs/revisao_independente.md](docs/revisao_independente.md) |

## O que o sistema confere sozinho

A bateria manual do módulo 4 continua em `tests/casos_afn.txt`, sem alterações no arquivo recebido. Cada linha contém padrão, cadeia e resultado esperado, separados por TAB; a cadeia vazia é representada por dois TABs consecutivos. Os 250 casos são executados nas três máquinas. Para essa bateria histórica, o alfabeto de compatibilidade é o conjunto de bytes 1..255, explicitado pelo teste; nenhum resultado esperado é produzido pelo próprio reconhecedor.

Para `(a|b)*c` sobre `{a,b,c}`, a suíte enumera **todas as cadeias de comprimento 0 até 4**, incluindo ε:

```text
1 + 3 + 9 + 27 + 81 = 121 cadeias
```

AFN, AFD e mínimo são comparados entre si e com a condição independente “um único `c` no fim, precedido apenas de `a`/`b`”. As três máquinas aceitam as mesmas **15** cadeias: `1 + 2 + 4 + 8`.

**O que essa comparação demonstra:** há concordância para todos os 121 casos enumerados. Uma única cadeia em que as máquinas discordam indica um defeito certo. O resultado esperado independente também detecta um caso em que as três concordam na resposta errada.

**O que ela não demonstra:** concordância até comprimento 4 é evidência, não prova geral de equivalência. Não cobre todas as cadeias maiores, todos os padrões possíveis nem, por si só, prova a minimalidade. Para o exemplo de três estados, a distinção entre inicial, final e poço é explicada na especificação. A suíte também verifica completude, contagens conhecidas, erros com posição e limites.

### Crescimento deliberado

O padrão `(a|b)*a(a|b){7}`, sobre `{a,b}`, foi escolhido para exigir memória dos últimos oito símbolos. Antes de executá-lo, foram registrados **52 estados no AFN, 257 no AFD e 256 no mínimo**. O resultado impresso foi exatamente **52/257/256**. A diferença de um estado entre AFD e mínimo corresponde a um subconjunto inicial redundante.

A previsão, sua justificativa e a saída real estão em [docs/crescimento.md](docs/crescimento.md). A suíte central repete esse experimento.

### Resultado observado nesta entrega

Em 28/11/2026, no Linux x86_64, com GCC 14.2.0 e C++17, a suíte terminou com código 0:

```text
M4: 250 casos; AFN 250/250; AFD 250/250; mínimo 250/250
Exaustivo (a|b)*c / Sigma=abc: 121 cadeias; aceitas 15/15/15; 0 divergências
Canônico: AFN 10 estados / 12 transições / 9 epsilon; mínimo completo 3 estados
Crescimento (a|b)*a(a|b){7}: AFN 52; AFD 257; mínimo 256 (previsão 52/257/256)
Limites: repetição, profundidade, nós e teto AFD verificados
TOTAL: 1889 verificações; 0 falhas
```

A compilação também foi conferida com `-Werror`, sem avisos. Dez casos adicionais foram propostos e executados por um agente de IA distinto do integrador; os 10 resultados coincidiram com as expectativas previamente registradas. Isso é uma revisão automatizada e **não comprova o requisito de teste por outra pessoa**.

A implementação usa somente C++17 padrão. Windows, macOS e a configuração CMake não foram executados neste ambiente, que não disponibilizava esses sistemas/ferramentas. Não se atribui a eles uma validação que não foi realizada.

## Entrega ao professor

O formato exigido é o link do commit enviado ao GitHub:

```text
https://github.com/<usuario>/<repositorio>/commit/<hash>
```

Depois de concluir o registro de teste humano e colocar estes arquivos no repositório correto, na raiz desse repositório:

```text
git add README.md CMakeLists.txt .gitignore include src tests docs
git commit -m "Integra reconhecedor de padroes dos modulos 1 a 5"
git push
git rev-parse HEAD
```

A identidade de autor e o remoto do grupo precisam estar configurados. Se o repositório ainda não tiver sido associado ao GitHub, configure o endereço correto e a branch antes do push. O último comando mostra o hash que deve compor o link. Abra esse endereço para verificar que o commit existe remotamente; se o repositório for privado, confirme que o professor é colaborador. Um hash ou arquivo local não comprova o envio.

## O que ainda não funciona ou não está concluído

- A linguagem é regular e orientada a bytes: não implementa retroreferências, lookaround, capturas, âncoras, classes Unicode por ponto de código ou o byte NUL como símbolo. O reconhecimento é da cadeia inteira. A sintaxe aceita está integralmente definida na especificação; extensões de outros motores não são prometidas.
- Alfabeto vazio, duplicatas e símbolos do padrão fora do alfabeto são recusados. Os limites são 1000 repetições, 500 níveis de grupo, 1.000.000 nós da árvore, 2.000.000 estados no AFN, 4096 estados no AFD, 1.000.000 membros de subconjuntos e 64.000.000 visitas a transições. Um padrão válido que ultrapasse esses recursos é recusado, sem truncamento da máquina.
- Falta o registro real de testes com padrões e cadeias propostos por uma pessoa de fora do grupo. Os resultados da revisão por IA não substituem esse registro.
- O repositório GitHub do compilador e o acesso de escrita não foram informados nesta execução. Não houve `git push`, não existe link de commit final comprovado por este trabalho e o acesso do professor ainda não foi verificado. A entrega formal permanece pendente até esses passos serem concluídos.
