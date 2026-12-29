# Guia de uso

**Português** · [English](USER_GUIDE.en.md)

## Abrir

Sempre pelo atalho na HOME. Pelo Álbum o console dá pouca memória, e o `log.txt` avisa: `opened as an applet`.
Para sair, feche pela HOME.

## Toque

O jogo do Vita usa a tela em menus, desenhos e golpes. Use a tela do Switch do mesmo jeito. No primeiro início aparece
um cartão explicando as formas de toque; ele é só um aviso, e todas funcionam sempre.

O Switch não tem o painel traseiro do Vita. O port ainda não tem um botão próprio para ele, e as partes da campanha que
podem exigi-lo não foram testadas.

## Imagem

**L3 + R3** alterna, durante a partida, entre 720x408 e 1440x408. A escolha é gravada.

As opções ficam em `settings.ini`. Edite com o jogo fechado:

| Opção | Valores |
|---|---|
| `full_res_world` | 0 ou 1 |
| `post_aa` | 0 desligado, 1 FXAA |
| `shadow_filter` | 0 desligado, 1 suave |
| `tex_soft` | de 0 (original) a 3; padrão 0.6 |
| `osd` | 0 ou 1: fps na tela |

Se quiser mais folga, comece desligando `full_res_world`.

## Registros

| Arquivo | O que tem |
|---|---|
| `log.txt` | a última partida: fps, memória e tempos da GPU |
| `log-anterior.txt` | a partida anterior |
| `prof.bin` | onde cada thread gastou o tempo |

## Ajustes para teste

Um arquivo `env.txt` na pasta do port aceita uma linha `NOME=valor` por ajuste:

| Nome | Efeito |
|---|---|
| `RECOMP_GFX_THREAD=0` | desenha na thread do jogo, como antes da 0.9 |
| `NX_FLIP_ASYNC=0` | o jogo volta a esperar o próprio quadro, como antes da 0.13 |
| `RECOMP_GPU_HALF_FWD=0` | shaders como antes da 0.11 |
| `RECOMP_GPU_NO_VSTAT=1` | vértices como antes da 0.10 |
| `NX_PROF=0` | desliga o medidor |
| `NX_LANGUAGE=pt` | avisos do port em português |

Se algo falhar, um de cada vez ajuda a achar a causa.
