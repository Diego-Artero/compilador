# Experimento de crescimento na determinização

## Previsão registrada antes da execução

Data: 28/11/2026. Esta seção foi escrita antes de executar o padrão abaixo nesta reformulação.

- Alfabeto: `{a, b}`.
- Padrão: `(a|b)*a(a|b){7}`.
- Linguagem: palavras cujo oitavo símbolo, contado a partir do fim, é `a`.
- Previsão para o AFN de Thompson: **52 estados**.
- Previsão para o AFD produzido por subconjuntos: **257 estados**.
- Previsão para o AFD mínimo completo: **256 estados**.

O trecho `(a|b)*` ocupa 8 estados, o `a` seguinte ocupa 2 e cada uma das sete cópias de `(a|b)` ocupa 6: `8 + 2 + 7 × 6 = 52`.

Um AFD precisa distinguir as `2^8 = 256` combinações dos últimos oito símbolos. Prefixos mais curtos podem ser completados à esquerda com `b` para essa interpretação. Na construção de Thompson adotada, o fecho inicial não contém as saídas dos ramos `a`/`b`; ele forma um subconjunto adicional, diferente do subconjunto alcançado após uma sequência de `b`. Esses dois estados são equivalentes na linguagem reconhecida. Por isso a previsão é `2^8 + 1 = 257` antes da minimização e `256` depois.

Não se prevê estado de erro alcançável nesse caso: a partir de qualquer prefixo, ainda é possível continuar com uma palavra aceita. A máquina continua completa sobre `{a,b}`.

Para a família `(a|b)*a(a|b){n-1}`, com `1 <= n <= 8`, a previsão é `6n + 4` estados no AFN, `2^n + 1` no AFD e `2^n` no mínimo. O padrão com `{12}` prevê 8.193 estados no AFD e deve exceder o limite implementado de 4.096, com erro controlado.

### Adendo ainda anterior à execução

A revisão da previsão identificou um detalhe para `n=1`: se o sufixo literal `(a|b){0}` for mantido, a árvore contém uma folha ε e Thompson acrescenta 2 estados. A forma escrita teria 12 estados; a forma sem esse sufixo identidade teria 10. O experimento exigido usará somente `n=8`, para o qual a previsão 52/257/256 acima permanece inalterada. A família foi apresentada para explicar o crescimento, não como bateria adicional.

## Execução e resultado observado

Comando executado depois do pré-registro, em 28/11/2026:

```text
./build/salmus --alfabeto ab "(a|b)*a(a|b){7}" abbbbbbb bbbbbbbb
```

Saída obtida:

```text
Padrao: "(a|b)*a(a|b){7}"
Alfabeto: "ab"
AFN: 52 estados, 61 transicoes, 44 transicoes vazias
AFD: 257 estados
AFD minimo: 256 estados
Cadeia "abbbbbbb": ACEITA
Cadeia "bbbbbbbb": RECUSA
```

| Máquina | Previsto antes da execução | Obtido | Diferença |
| --- | ---: | ---: | ---: |
| AFN | 52 | 52 | 0 |
| AFD | 257 | 257 | 0 |
| AFD mínimo | 256 | 256 | 0 |

As previsões principais coincidiram com a medição. O crescimento de 52 para 257 estados decorre de o AFD precisar representar simultaneamente os caminhos possíveis do AFN. A minimização funde somente o estado inicial redundante nessa família. Portanto, a minimização não elimina o crescimento exponencial inerente ao padrão.

A distinção entre as 256 combinações pode ser justificada: para duas memórias de oito símbolos que diferem em uma posição, acrescente a quantidade de `b` necessária para levar essa posição à oitava a partir do fim. Uma das palavras será aceita e a outra recusada. As memórias não podem ser fundidas em um único estado.

A suíte central repete automaticamente o experimento e verifica 52/257/256. Ela também verifica que a variante com `{12}` falha de forma controlada ao tentar ultrapassar 4096 estados; não altera nem trunca a máquina para fazê-la caber.
