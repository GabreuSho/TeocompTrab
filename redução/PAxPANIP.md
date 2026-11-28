# PA x PANIP

## Problemas
### Problema da Aceitação (PA)
Recebe uma maquina de turing e uma entrada `(M, w)` e responde se `M` aceita `w`.

### Problema da Aceitação em Número ímpar de Passos (PANIP)
Recebe uma maquina de turing e uma entrada `(M, w)` e responde se `M` aceita `w` com um numero impar de passos.

## Redução

Para fazer a redução primeiro podemos manter a palavra `w` do PANIP igual ao `w`, neste caso iremos mexer exclusivamente na maquina M.

Para garantir a transformação da resposta podemos pensar em um automato equivalente a maquina `M` para a palavra `w`. Note que esse automoto vai possuir um numero finito de estados, portanto podemos criar um novo automato com 2k estados, onde cada estado previamente existente vai ter um correspondente nos novos estados. A ideia é que os `k` novos estados sejam estados de movimento par, então podemos separar os estados entre `q_0`, `q_1`, `q_2`, `...`, `q_k` originais e para os novos estados podemos colocar o sufixo `p`, tendo então os estados `pq_0`, `pq_1`, `pq_2`, `...`, `pq_k`. pegamos todas as arestas que saem de um estado `q_i`, removemos todas as ligações para os outros estados `q_j` e conectamos nos respectivos `pq_j`.

Note que com esta configuração o estado da maqina fica alternando entre um estado `pq_i` e um `q_i`, isso significa que o prefixo `p` guarda a informação sobre paridade de passos, ajustamos o estado inicial para o estado `pq_0` e deixando o estado `q_0` não incial, todos os estados finais originais `q` devem ser mantidos finais, os estados equivalentes `pq` devem ter um `epsilon` passo adicionado antes do seu respectivo estado final, para que a aceitação seja feita em um numero impar de passos obrigatoriamente.

Ao final disso, temos uma maquina que sempre que aceita a palavra `w`, obrigatoriamente aceita com um numero ímpar de passos, desta forma, fica evidente que a redução proposta preserva as respostas entre os problemas, caso tivessemos uma maquina capaz de resolver o PANIP, poderiamos resolver o PA.
