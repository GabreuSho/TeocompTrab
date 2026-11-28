# Redução HAMPATH => TSP
## Descrição dos problemas 

### Caminho Hamiltoniando (HAMPATH)
Sendo a tripla `(G, s, t)` uma instancia de HAMPATH, `G` um `digrafo`; `s` e `t` vertices pertencentes a G. Existe caminho Hamiltoniando em `G` de `s` para `t`?

### Caixeiro viajante (TSP)
Sendo a tupla `(G, k)` uma instancia de TSP, `G` um `digrafo` com `pesos nas arestas` ; `k` um inteiro positivo. Existe `ciclo Hamiltoniando` em `G` com valor total menor que `k`?

## Redução
Para esta redução vamos aproveitar o fato de ambos os problemas operarem sobre um `digrafo`, o `digrafo G'` terá o mesmo conjunto de `Vertices` que `G`; Note que, se há `caminho Hamiltoniando` em `HAMPATH`, a adição de uma aresta de custo `0` entre `s` e `t` ja garante um `ciclo Hamiltoniando`. Logo, adicionamos esta aresta; Note também que se todas as `arestas` que compoẽ o `caminho Hamiltoniando` do `HAMPATH` participarem de `G'` temos, com a aresta de custo zero já existente, um `ciclo Hamiltoniando`, para garantir preservação da resposta podemos fazer com que: Toda `aresta` pertencente ao grafo `G` possui peso `1`; Toda aresta pertencente ao complemento de `G` (exceto a aresta de custo `0` adicionada anteriormente) possui peso 2.

Note que, se temos então `caminho Hamiltoniando` para o problema `HAMPATH`, temos também este caminho com custo `m` (numero de arestas), como cada aresta liga todos os nodos uma unica vez, temos `n-1` arestas de peso `1`, totalizando um peso total `n-1`, somado a aresta de peso `0` continua sendo `n-1`, portanto temos um `ciclo Hamiltoniando` de peso `n-1`, caso não haja `caminho Hamiltoniando` no problemaa `HAMPATH` a transformação para o segundo problema garante a existencia de um `ciclo Hamiltoniando` porém necessariamente precisará passar por uma aresta de peso `2`, considerando o melhor dos casos onde passamos por `m` arestas com uma unica de peso `2` ficamos com um valor total (usando a aresta de peso `0`) `n`, tomando `k = n` temos que:
caso exista `caminho Hamiltoniando` no primeiro problema o valor total do `ciclo Hamiltoniando` no TSP será `k-1` que obviamente é menor que `k`, porém caso não exista caminho necessariamente passamos a ter pelo menos peso minimo de `k` que não é menor que `k`, logo a resposta é preservada pela transformação.
