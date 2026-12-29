# GBA Native

[English](README.md)

Transforma jogos de Game Boy Advance em programas de Windows. Você escolhe um arquivo `.gba`, e ele acha o código do jogo, traduz pra C, compila e roda.

![Mega Man Battle Network e Pokémon FireRed rodando no GBA Native](docs/games.gif)

[![BETA: seus jogos, agora em português!](docs/beta-pt.png)](#texto-dos-jogos-em-português-beta)

**Nenhum jogo vem junto.** Use ROMs extraídas dos seus próprios cartuchos.

## Como usar

Você precisa do Windows 10 ou 11 de 64 bits e de uns 500 MB livres. Não precisa instalar nada. O programa em si está em inglês.

1. [Baixe o zip](https://github.com/mmonfardini/gba-native/releases/latest/download/gba-native-windows-x64.zip) e extraia tudo pra uma pasta normal.
2. Coloque seus arquivos `.gba` na pasta `games`. Se a ROM estiver zipada, extraia antes.
3. Abra o `gba-native.exe`, escolha o jogo com as setas e aperte Enter.

![Abrindo um jogo pela primeira vez: lista de jogos, preparação e o jogo rodando](docs/boot.gif)

*A parte da preparação está acelerada aqui.*

A primeira vez de cada jogo levou de 25 a 50 segundos no PC de teste. Depois disso ele abre na hora. Os saves ficam na pasta `saves`.

O Windows pode avisar que o fornecedor é desconhecido, porque o programa não é assinado. Só continue se você baixou desta página. Também dá pra compilar você mesmo, como mostrado mais abaixo.

### Texto dos jogos em português (beta)

O GBA Native consegue traduzir o texto dos jogos do inglês pro português enquanto você joga. Roda no seu PC, sem internet, sem conta e sem custo.

1. Abra **Options** e mude **Game text** para **Português**. Vem desligado.
2. Abra um jogo. A primeira vez demora mais, porque o programa também aprende as letras daquele jogo.

Uma cópia escondida do jogo joga um pouco na frente, então a tradução geralmente fica pronta antes do texto aparecer. Isso usa uns 400 MB de memória a mais.

É uma versão beta. Só foi testada nos primeiros minutos dos dois jogos listados em [Situação atual](#situação-atual):

- Menus e a tela de escolher nome ficam em inglês de propósito.
- Algumas falas ainda aparecem em inglês, principalmente as bem curtas.
- É tradução automática, então algumas frases saem estranhas ou erradas.
- Por enquanto, só tem português do Brasil.

### Controles

Dá pra mudar todos em **Options > Controls**.

| Botão do jogo | Teclado | Xbox | PlayStation |
|---|---|---|---|
| Andar | Setas | Direcional ou analógico esquerdo | Direcional ou analógico esquerdo |
| A / B | X / Z | A / B | Xis / Bola |
| L / R | A / S | LB / RB | L1 / R1 |
| Start / Select | Enter / Backspace | Start / Back | Options / Share |
| Menu de pausa | Esc | Apertar os dois analógicos | PS, ou apertar os dois analógicos |

| Tecla | O que faz |
|---|---|
| Esc | Opções, ou menu de pausa durante o jogo |
| F2 | Suavização: original, leve ou completa |
| F3 | Mostra ou esconde o console em volta do jogo |
| F11 | Tela cheia |
| Tab (segurar) | Acelera o jogo |

![Opções](docs/screenshot-options.png)

## Como funciona

![Diagrama: o código do jogo é encontrado, traduzido pra C e compilado, e depois roda com uma camada de PC pra vídeo, som, controles e saves](docs/como-funciona.svg)

| Arquivo | Pra que serve |
|---|---|
| `launcher.c` | Lista de jogos |
| `recomp.js` | Acha o código do jogo e traduz pra C |
| `runtime.c`, `cpu.h` | Vídeo, som, memória, timers, saves e funções da BIOS |
| `interp.h` | Reserva pro código que o tradutor não achou |
| `ui.h` | Visual do console, menus, controles e suavização |
| `translate.h`, `translate/` | Tradução do texto dos jogos (beta) |
| `build.js` | Roda o tradutor e o compilador |
| `release.js` | Gera o zip pronto pra usar |

Pra conferir a tradução, os mesmos comandos rodaram no código traduzido e só na reserva. Todos os quadros bateram nos dois jogos testados.

## Compilar você mesmo

Precisa de cerca de 1 GB livre.

1. Instale o [Node.js](https://nodejs.org).
2. Baixe este projeto em **Code > Download ZIP** e extraia.
3. Baixe o `llvm-mingw-<versão>-ucrt-x86_64.zip` nas [releases do llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases). Testado com a versão 20261215.
4. Crie uma pasta chamada `toolchain` dentro do projeto e extraia o zip nela. Tem que ficar assim:

```
gba-native/
  build.js
  toolchain/
    llvm-mingw-20261215-ucrt-x86_64/
      bin/
```

5. Abra um terminal na pasta do projeto e rode:

```
node build.js
```

Isso cria o `gba-native.exe`.

Pra ter a tradução do texto dos jogos, rode também `node translate/get.js`. Ele baixa o tradutor e o modelo, uns 41 MB.

Pra gerar o zip pronto, rode `node translate/get.js` uma vez e depois `node release.js`. Ele sai na pasta `release`.

## Situação atual

Experimental.

| Jogo | O que foi testado |
|---|---|
| Mega Man Battle Network (USA) | Começo, menus, save, batalhas automáticas |
| Pokémon FireRed (USA) | Introdução, escolha de nome, primeiro quarto, save |

O que falta:

- Cabo link, relógio, sensor de movimento, sensor de luz e vibração.
- O tempo é aproximado, então alguns jogos podem se comportar de forma estranha.
- Saves do tipo EEPROM não foram testados. Os de SRAM e Flash funcionam nos jogos acima.
- O DualShock 3 precisa de um driver de terceiros.

## Deu problema?

| O que aparece | O que fazer |
|---|---|
| "Compiler not found" ou "Install Node.js first" | Extraia o zip inteiro de novo. Se você compilou, confira os passos |
| "Failed. See build-log.txt" | O motivo está no fim do `build-log.txt` |
| "The game stopped. See log.txt" | Abra uma issue com o nome do jogo, a região e o `log.txt` |
| O jogo ficou estranho depois de atualizar | Apague a pasta dele em `cache`. Os saves continuam lá |

Nunca anexe ROMs, saves ou qualquer coisa da pasta `cache` em uma issue.

## Créditos

- [Silenthal/bn1](https://github.com/Silenthal/bn1), um disassembly que ajudou a entender o primeiro jogo. Nenhum código dele está aqui.
- O xBR, do Hyllian, que inspirou o filtro de suavização. Esta é uma implementação separada.
- [Bergamot Translator](https://github.com/browsermt/bergamot-translator) e o modelo inglês-português da [Mozilla](https://github.com/mozilla/translations), usados na tradução do texto dos jogos.
- [FrequencyWords](https://github.com/hermitdave/FrequencyWords), do Hermit Dave, a lista de palavras em inglês.
- Feito com o Claude Code.

## Licença

O código usa a [licença MIT](LICENSE), que não cobre nenhum jogo. A lista de palavras `translate/words.txt` usa a CC BY-SA 4.0, e o tradutor e o modelo usam a MPL 2.0. Veja o [translate/CREDITS.txt](translate/CREDITS.txt).

Este é um projeto de fã, sem ligação com a Nintendo, a Capcom ou qualquer outra empresa de jogos. Não compartilhe ROMs nem o conteúdo de `games`, `cache` ou `saves`: ali tem jogos ou código derivado deles.
