# Interface gráfica

A pasta `gui/` (interface, leitor de arquivos e exemplos) foi gerada com IA
(Claude). Ela só usa a interface pública da `TwoTapeMT` (`setInput`, `step`,
`halted`, `accepted`) e não altera o simulador.

## Compilar e rodar

Requer Qt6 e pkg-config. No terminal MSYS2 UCRT64:

    pacman -S mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-pkgconf
    cd 3-ImplementacaoMT2fitas/gui
    make run

## Formato `.mt2`

    // comentario
    inicial: q0
    aceita: qA
    q0 @ _ -> q1 @ _ D P

Cada transição é `estado lê1 lê2 -> próximo escreve1 escreve2 move1 move2`.
`_` é o branco; `E`, `P` e `D` são esquerda, parado e direita. O `@` no início
da fita 1 é colocado automaticamente. Sem transição aplicável, a máquina
rejeita. A interface para após 1.000.000 de passos.

## Editar na janela

Dê dois cliques numa célula para editar, ou use `+ Transição`/`− Transição`.
`Aplicar` valida e reinicia a simulação; `Salvar...` grava um `.mt2` (os
comentários do arquivo original não são mantidos). Célula vazia em
`Lê` ou `Escreve` vale como branco (`_`).

## Máquinas de teste

Em `exemplos/`, o comentário no topo de cada arquivo diz o que ela faz e quais
entradas aceita e rejeita. Os arquivos de `exemplos/invalidos/` devem ser
recusados ao abrir, com o erro indicado no comentário.
