# Histórico de versões

**Português** · [English](CHANGELOG.en.md)

Cada versão foi testada no console antes da seguinte. Todas são de 28/12/2026. O repositório começa na 0.13.0;
as anteriores estão aqui como registro.

## 0.13.0

**30 fps travados no prólogo, também no tiroteio, em alta resolução.**

- O jogo não espera mais o próprio quadro ser desenhado: quem espera é a thread de exibição, como no Vita.
- As opções agora são gravadas. No Switch, renomear um arquivo não substitui o que já existe, e elas se perdiam.
- Alta resolução (1440x408) ligada por padrão.
- A busca por menus na tela roda a cada quatro quadros durante a partida.

## 0.12.0
- FXAA, sombras suaves em 4 amostras e alta resolução com L3 + R3.
- No teste: mínimo de 25 fps no tiroteio em alta resolução.

## 0.11.0
- Shaders de pixel mais leves: os valores de meia precisão não são mais convertidos a cada passo. O tempo de GPU por
  quadro caiu para cerca da metade.
- Texturas mais macias (`tex_soft`).

## 0.10.0
- Vértices que não mudam ficam na GPU.
- A tela só é apresentada quando há quadro novo.
- Tempo de GPU por programa de shader no registro.

## 0.9.0
- Desenho em uma thread própria.
- Código do jogo recompilado com um cabeçalho de runtime mais enxuto: de 86 para 55 MB. O antigo e o novo foram
  comparados com dados aleatórios em um emulador.
- Cena aberta de 15 para 23 fps.

## 0.8.0
- Botão **+** corrigido (todos os botões depois dele estavam deslocados).
- Leitura do controle sem esperar a tela, com menos atraso.
- Funções mais usadas agrupadas no executável.

## 0.7.0
- Passes de conversão de imagem com os números fixados no shader: menu de 20 para 41 fps.

## 0.6.0
- Proteção de memória corrigida: as texturas deixaram de ser conferidas inteiras a cada quadro.
- Contador de fps na tela e tempo de GPU por alvo no registro.

## 0.5.0
- Primeiro controle de escrita em texturas e um medidor de desempenho.

## 0.4.0
- **Primeira versão jogável**, de 4 a 6 fps. O SDL recusava o driver por ele não ser certificado.

## 0.3.0
- Corrigida a falha ao abrir: o driver precisa do registrador TPIDR_EL0, que a libnx deixa em zero.

## 0.2.0
- Vídeo pela GPU, som, controle e toque.

## 0.1.0
- O jogo inicia no console, ainda com a tela preta.
