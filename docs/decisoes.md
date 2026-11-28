# Decisões, alternativas e origem do código

## Decisões da implementação final

Cada decisão abaixo inclui as alternativas descartadas e o motivo. A especificação operacional correspondente está em [`especificacao.md`](especificacao.md).

| Decisão adotada | Alternativas descartadas | Razão e consequência |
| --- | --- | --- |
| Entregar somente padrão → AST → AFN → AFD → AFD mínimo → reconhecimento. | Manter o interpretador musical completo ou acrescentar síntese de áudio. | O escopo final solicitado é o reconhecedor formal. Módulos da linguagem hospedeira não participam do executável nem dos testes desta entrega. |
| Seis tipos de nó: símbolo, ε, ∅, concatenação, alternância e fecho. | Um nó para cada conveniência (`+`, `?`, classe, coringa, quantificadores) ou confundir ε com ∅. | Preserva o núcleo do módulo 2 e concentra as reduções no leitor. Thompson precisa de seis casos explícitos; ε e ∅ reconhecem linguagens diferentes. |
| AST em vetor de nós com filhos por índice, criados antes dos pais. | Ponteiros com alocação por nó ou uma representação textual reanalisada em cada etapa. | O vetor facilita percursos, contagem e cópias com deslocamento de índices. As etapas seguintes recebem uma estrutura definida, sem reler a notação do usuário. |
| `+` e quantificadores geram cópias distintas das subárvores. | Compartilhar o mesmo índice entre ocorrências ou adicionar tratamento especial em Thompson. | O contrato recebido é de árvore, não de grafo compartilhado; cada ocorrência produz seu próprio fragmento. O custo dessa expansão é explícito e limitado. |
| Alfabeto explícito, não vazio, sem duplicatas, composto por bytes `1..255`. | Inferir Σ apenas dos literais do padrão; fixar o alfabeto musical incompleto anterior; tratar caracteres Unicode como unidades. | Coringa, complemento e completude precisam de um universo definido. O modelo de bytes cabe na representação existente e tem posições previsíveis. Unicode por ponto de código exigiria outra representação. |
| NUL é exclusivo das transições ε internas. | Aceitar NUL como símbolo mantendo o mesmo campo ou redesenhar a transição para uma variante rotulada. | Na estrutura recebida, zero já representa ε. Recusá-lo evita misturar símbolo consumido com transição sem consumo. A restrição é documentada no alfabeto. |
| Todo literal e todo membro de classe/intervalo precisa pertencer a Σ. | Ampliar Σ silenciosamente, recortar classes pela interseção ou aceitar exclusões de símbolos externos. | A configuração fornecida pelo usuário permanece estável. Um erro de escrita não muda implicitamente o universo do padrão. |
| AFN como tabela de adjacência: vetor de listas de transições. | Matriz densa estado × símbolo × destino ou nomes textuais usados como identidade dos estados. | Thompson produz poucas arestas por estado e pode ter vários destinos para o mesmo símbolo. A lista representa essas arestas diretamente, sem reservar uma matriz densa. |
| AFD como vetor de linhas `array<Estado, 256>`, com finais e alfabeto associados. | Mapas de símbolos em cada estado ou compactação especializada por intervalos. | Bytes fornecem um índice direto para a transição. A tabela favorece consulta previsível e inspeção simples; aceita o custo de reservar 256 posições por estado, mesmo com Σ pequeno. |
| Subconjuntos do AFN como vetores ordenados e sem duplicatas. | Vetor dependente da ordem de descoberta, estados repetidos ou uma string ad hoc como chave. | Dois conjuntos matematicamente iguais precisam identificar o mesmo estado do AFD. A forma canônica permite comparação estrutural sem estados duplicados artificiais. |
| Movimento vazio cria o subconjunto vazio, usado como estado poço. AFD completo sobre Σ. | Omitir transições, tratar ausência como um segundo mecanismo de erro ou retirar o poço da contagem. | Uma função de transição total simplifica simulação e minimização. A contagem representa a máquina realmente entregue, incluindo o poço quando alcançável. |
| Minimização por Hopcroft, com remoção de inalcançáveis e renumeração por busca em largura. | Apenas renomear estados; chamar o AFD determinizado de mínimo; usar checagem por pares como algoritmo principal. | A partição precisa separar estados distinguíveis e unir apenas equivalentes. Hopcroft implementa essa redução; renumeração posterior estabiliza a apresentação, sem substituir a minimização. |
| Reconhecimento da cadeia inteira. | Busca de substring, captura de trechos ou correspondência apenas de prefixo como comportamento da CLI. | A tarefa é decidir pertencimento à linguagem do padrão. Uma palavra só é aceita se toda a entrada foi consumida e o estado resultante é final. |
| Sem bibliotecas prontas de regex, inclusive nos testes. | Comparar contra `std::regex`, regex de Python ou outro motor externo. | O próprio projeto precisa realizar a construção formal. Os oráculos vêm dos casos fornecidos, de propriedades simples e da comparação entre as três máquinas implementadas. |
| C++17 e biblioteca padrão; construção direta e CMake opcional. | Dependência obrigatória de Python, frameworks de teste, pacotes externos ou extensão específica de um compilador. | Mantém execução e validação reproduzíveis com a mesma ferramenta hospedeira. A disponibilidade de cada compilador/plataforma deve ser registrada sem alegar testes que não ocorreram. |
| Limites explícitos para expansão e determinização. | Crescimento sem teto ou truncamento silencioso de autômatos. | A expansão pode aumentar a AST e a determinização pode crescer exponencialmente. Falhar com diagnóstico preserva o significado; cortar estados alteraria a linguagem reconhecida. |
| Posições de byte: API em base 0, CLI em base 1. | Misturar índices de bytes com caracteres Unicode ou usar bases diferentes sem informar. | Preserva o contrato do módulo recebido e oferece uma posição legível na CLI. Erros no fim da entrada podem apontar para a posição seguinte ao último byte. |
| Distinguir revisão automatizada de teste por outra pessoa. | Identificar um agente de IA como pessoa ou usar o rótulo “independente” para alegar validação humana. | O requisito humano exige um relato humano verificável. A divisão em agentes ajuda a revisão técnica, mas não fornece essa evidência. |

## Origem e aproveitamento

| Componente | Origem declarada e tratamento |
| --- | --- |
| `02_regex.h` e `02_regex.cpp` | Módulo de leitura e redução enviado pelo usuário em `files(1).zip`; adaptado nesta conversa para a integração e o alfabeto explícito. |
| `04_afn.h` e `04_afn.cpp` | Construção de Thompson e simulação enviadas no mesmo ZIP; interfaces e validações foram ajustadas para conectar a determinização. |
| `tests/casos_afn.txt` | Os 250 casos do módulo 4 enviados pelo grupo. A bateria é preservada como insumo, sem substituir seus vereditos por resultados gerados pelo programa. |
| `05_afd.h` e `05_afd.cpp` | Determinização, representação de AFD e minimização implementadas com assistência de ChatGPT nesta conversa. Não eram esse módulo integrado no ZIP recebido. |
| Ponto de entrada, construção, testes adicionais e documentação | Produzidos ou reformulados com assistência de ChatGPT nesta conversa, para o escopo final de reconhecedor. |
| Integração musical anterior | Também foi assistida por IA nesta conversa; não constitui o produto final desta entrega e seus módulos hospedeiros foram excluídos do escopo. |

Não foi incorporado trecho de código de uma fonte externa de terceiros durante esta implementação. Essa declaração descreve o trabalho desta conversa; não constitui auditoria de autoria individual dos arquivos originalmente enviados pelo grupo.

O guia do Moodle identificado pelo item **335166** não pôde ser consultado: a tentativa de acesso/pesquisa não forneceu seu conteúdo. Portanto, não se declara conformidade verificada com esse guia. Os critérios implementados são os requisitos disponíveis na conversa e os insumos entregues.

## Evidências e pendências

Os resultados efetivamente executados devem ser lidos no relatório de validação da entrega. Os dez casos pré-registrados por revisão automatizada e a distinção em relação à revisão humana estão em [`revisao_independente.md`](revisao_independente.md).

Faltam o relato de teste por uma pessoa diferente e o destino/acesso de GitHub necessário para publicar e comprovar a entrega naquele serviço. Nenhum desses fatos pode ser inferido apenas da presença dos arquivos locais.
