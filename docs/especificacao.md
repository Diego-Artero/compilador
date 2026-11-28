# Especificação do reconhecedor de padrões

## 1. Escopo

O programa recebe um alfabeto finito, um padrão e uma ou mais cadeias. Compila o padrão em uma árvore reduzida ao núcleo, constrói seu AFN por Thompson, determina o AFD, minimiza esse AFD e responde se cada cadeia pertence à linguagem reconhecida.

O executável desta entrega reconhece **padrões regulares**. Não interpreta programas musicais `.icxc`, não gera áudio e não inclui o lexer, o parser de comandos ou o interpretador musical da integração anterior.

Todos os módulos e testes executáveis usam C++17 e a biblioteca padrão, sem biblioteca pronta de expressões regulares. O padrão não é delegado a um motor externo nem a outro reconhecedor regular usado como oráculo.

## 2. Entrada e alfabeto

Exemplo de invocação:

```text
salmus --alfabeto abc "(a|b)*c" ababac abab
```

`--alfabeto` recebe os bytes literais do argumento. Não decodifica escapes: o texto `\n` nesse argumento representa barra e letra `n`, não uma quebra de linha. O padrão é o argumento seguinte; os demais argumentos são cadeias independentes, e ao menos uma cadeia deve ser informada. Use aspas para proteger metacaracteres da interpretação pelo terminal.

Sem argumentos, a entrada padrão recebe três linhas, nesta ordem:

```text
abc
(a|b)*c
ababac
```

Uma terceira linha vazia representa a cadeia vazia. Esse modo fornece uma forma de testar ε sem depender do tratamento de argumentos vazios de cada terminal.

Σ é explícito, não vazio, sem símbolos repetidos, e pode conter bytes de `1` a `255`. NUL, o byte zero, é recusado porque identifica transições ε na representação interna. O vocabulário da sintaxe regular usa metacaracteres ASCII. O reconhecimento é de **bytes**, não de pontos de código Unicode: um caractere UTF-8 pode ocupar várias posições e transições.

Todo símbolo literal do padrão precisa pertencer a Σ. A exigência vale também para cada símbolo de uma classe e de seus intervalos, inclusive nas classes negadas. Por exemplo:

| Σ | Padrão | Situação |
| --- | --- | --- |
| `abc` | `[a-c]` | Válido: `a`, `b` e `c` pertencem a Σ. |
| `ac` | `[a-c]` | Inválido: o intervalo inclui `b`, ausente de Σ. |
| `abc` | `[^z]` | Inválido: `z` não pertence a Σ. |
| `abc` | `[^a-c]` | Válido: seu complemento é vazio e reduz a linguagem vazia. |
| `abc` | `.` | Reconhece exatamente um dos bytes `a`, `b` ou `c`. |

Uma cadeia que contém byte fora de Σ é recusada com aviso de posição e retorno de erro de entrada. Cadeias dentro de Σ são aceitas ou recusadas normalmente.

## 3. Gramática do padrão

Na EBNF, `{ ... }` indica repetição da regra e `[ ... ]` indica trecho opcional. Os delimitadores entre aspas pertencem à sintaxe escrita.

```ebnf
regex        = alternancia ;
alternancia  = concatenacao, { "|", concatenacao } ;
concatenacao = repeticao, { repeticao } ;
repeticao    = atomo, [ "*" | "+" | "?" | limites ] ;
limites      = "{", NATURAL, [ ",", [ NATURAL ] ], "}" ;
atomo        = SIMBOLO | escape | "." | classe
             | "(", alternancia, ")" ;
classe       = "[", [ "^" ], item, { item }, "]" ;
item         = SIMBOLO_CLASSE
             | SIMBOLO_CLASSE, "-", SIMBOLO_CLASSE ;
```

`NATURAL` é uma sequência não vazia de dígitos ASCII. Repetição tem precedência sobre concatenação, que tem precedência sobre alternância. Assim, `ab*` significa `a` seguido de zero ou mais `b`; `(ab)*` repete o par. Espaços não são descartados no padrão: um espaço literal precisa pertencer ao alfabeto e faz parte da expressão.

Os metacaracteres `\ | ( ) [ ] * + ? { } .` precisam de escape quando usados como símbolos literais. Dentro de uma classe, `^` no início indica complemento e `-` pode indicar intervalo; `\^` e `\-` eliminam a ambiguidade. Hífen imediatamente antes de `]` é literal; nas demais posições, prefira `\-` para tornar explícita essa intenção.

Escapes aceitos:

- Metacaracteres literais: `\\`, `\|`, `\(`, `\)`, `\[`, `\]`, `\*`, `\+`, `\?`, `\{`, `\}`, `\.`, `\^`, `\-`.
- `\n`, `\r`, `\t`, que denotam os bytes de quebra de linha, retorno e tabulação, respectivamente.
- `\xHH`, com dois dígitos hexadecimais; `\x00` é inválido. O byte decodificado também precisa pertencer a Σ.

Padrão vazio, alternativa vazia (`a|`), grupo vazio (`()`), classe vazia (`[]`), intervalo invertido (`[c-a]`) e repetição empilhada (`a**`) são erros. Para reconhecer a cadeia vazia, use uma expressão válida como `a{0}` ou `a?`, com `a` presente no alfabeto.

Não há capturas, retroreferências, lookahead, lookbehind ou âncoras de início/fim. O reconhecimento já exige a cadeia completa. Parênteses servem para agrupamento. Capturas isoladas não implicam não regularidade; retroreferências gerais exigem recursos além dos autômatos finitos empregados aqui.

## 4. Núcleo e reduções do módulo 2

A AST possui três operadores e três folhas, totalizando **seis tipos de nó**:

| Tipo | Significado |
| --- | --- |
| Símbolo | Reconhece um único byte de Σ. |
| Cadeia vazia, ε | Reconhece somente a cadeia de comprimento zero. |
| Linguagem vazia, ∅ | Não reconhece cadeia alguma, nem ε. |
| Concatenação | Reconhece uma palavra da esquerda seguida de uma palavra da direita. |
| Alternância | Reconhece uma palavra de qualquer uma das alternativas. |
| Fecho | Reconhece zero ou mais repetições do filho. |

Todas as conveniências da entrada desaparecem durante a leitura:

| Entrada | Árvore resultante |
| --- | --- |
| `x+` | `concat(x, fecho(copia(x)))` |
| `x?` | `alt(x, ε)` |
| `x{n}` | Concatenação de `n` cópias; para zero, ε. |
| `x{n,}` | `n` cópias seguidas do fecho de outra cópia. |
| `x{n,m}` | `n` cópias obrigatórias seguidas de `m−n` cópias reduzidas a `alt(x, ε)`. |
| `[abc]`, `[a-c]` | Alternância dos símbolos `a`, `b` e `c`. |
| `[^abc]` | Alternância dos símbolos de Σ que não estão na classe; ∅ se não sobra nenhum. |
| `.` | Alternância de todos os símbolos de Σ. |
| `(x)` | A própria árvore de `x`. |

As cópias são subárvores distintas com índices ajustados. Os filhos são criados antes dos pais. Não há nó de `+`, `?`, classe, grupo, coringa ou quantificador no AFN: Thompson trata apenas os seis construtores do núcleo.

## 5. Autômatos e reconhecimento

O AFN de Thompson possui uma entrada e uma saída para cada fragmento. A execução calcula o fecho ε no estado inicial e após consumir cada símbolo. Os conjuntos ativos não repetem estados, inclusive quando há ciclos ε.

A determinização representa cada estado como um conjunto de estados do AFN, em vetor ordenado e sem duplicatas. O conjunto inicial é o fecho ε do estado inicial do AFN. Um subconjunto é final quando contém o estado final do AFN.

As transições são calculadas para cada símbolo de Σ. Um movimento sem destino produz o conjunto vazio, que corresponde ao estado poço. O AFD é completo sobre Σ: existe uma transição para cada par estado/símbolo. O poço entra na contagem quando é alcançável. Bytes fora de Σ não são símbolos dessa máquina.

A minimização remove inalcançáveis e refina partições de estados por Hopcroft. O resultado é um AFD equivalente, completo sobre o mesmo alfabeto. Os identificadores de estados não têm significado semântico; a numeração final segue busca em largura para tornar a apresentação repetível.

### Referência conferível: `(a|b)*c` sobre `abc`

O AFN contém 10 estados, 12 transições, das quais 9 são ε. Os três símbolos geram seis estados; alternância e fecho acrescentam dois cada. São três transições com símbolo, quatro transições ε da alternância, quatro do fecho e uma da concatenação: doze transições, nove vazias. O AFD mínimo tem três estados, incluindo o poço:

| Estado conceitual | `a` | `b` | `c` | Final? |
| --- | --- | --- | --- | --- |
| Inicial: ainda pode ler `a`/`b` | Inicial | Inicial | Final | Não |
| Final: já leu o `c` terminal | Poço | Poço | Poço | Sim |
| Poço | Poço | Poço | Poço | Não |

Os três estados são distinguíveis: ε separa o estado final dos demais; a continuação `c` separa o inicial do poço. Isso fundamenta o mínimo de três estados, além da medição do programa.

Até comprimento 4 sobre `abc`, existem `1 + 3 + 9 + 27 + 81 = 121` cadeias. Dessas, `1 + 2 + 4 + 8 = 15` terminam com um único `c` precedido apenas de `a`/`b`. O teste de comparação deve enumerar as 121 e conferir AFN, AFD e AFD mínimo contra essa condição, sem biblioteca regex.

## 6. Diagnósticos, resultado e limites

O reconhecimento normal escreve `ACEITA` ou `RECUSA` para cada cadeia e retorna código `0`, inclusive quando a palavra não pertence à linguagem. Uso incorreto, alfabeto inválido, padrão inválido, cadeia fora de Σ ou limite de recurso retornam código `1`.

Erros de padrão apresentam posição de byte iniciada em **1** na CLI. As APIs conservam índices iniciados em **0**. Para grupo sem fechamento, a posição pode indicar o ponto logo após o último byte. Avisos de símbolo fora do alfabeto identificam a posição dentro da cadeia.

Limites de implementação: contagens de repetição até 1000; até 500 grupos aninhados; até 1.000.000 nós na AST; até 2.000.000 estados no AFN; até 4096 estados no AFD; até 1.000.000 membros acumulados nos subconjuntos únicos; e até 64.000.000 visitas a transições na determinização. Exceder um limite produz erro controlado, sem alegar que o padrão deixou de ser regular.

Os limites e a expansão explícita de classes/coringa fazem parte do comportamento desta implementação. A análise de crescimento e os números observados ficam no relatório específico da entrega, para distinguir derivação teórica de medição.
