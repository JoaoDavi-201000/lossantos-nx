# Compilar lossantos-nx 2.0.0

Este roteiro usa Bash no Linux x86-64 ou WSL2, dentro do sistema de arquivos Linux. Comece na raiz do repositório e use um caminho curto, sem espaços. Extraia o ZIP com os diretórios intactos. A compilação ocupa mais espaço do que o ZIP. Dependências, produtos intermediários e arquivos pessoais ficam de fora do pacote de fontes.

## 1. Preparar o PC

Use Python 3.11+, Git, CMake 3.25+, Ninja, Clang 18+ com biblioteca padrão C++23, pkg-config e as dependências Linux do SDK. No Ubuntu, confirme a presença de `libx11-xcb-dev`, `libwayland-dev`, `libzstd-dev`, `libvulkan-dev` e das bibliotecas de desenvolvimento de áudio e vídeo da sua distribuição. Consulte também o [SDK incluído](../sdk/README.md). Para o Switch, instale devkitPro com devkitA64, libnx, deko3d, uam, nacptool, elf2nro, zlib e zstd compiladas para Switch. Não use as bibliotecas x86-64 na etapa ARM64.

```bash
python3 tools/check_public.py
export DEVKITPRO=/opt/devkitpro
export PATH="$DEVKITPRO/tools/bin:$DEVKITPRO/devkitA64/bin:$PATH"
export JOBS=2
python3 tools/fetch_thirdparty.py
```

O último comando obtém o SDK base e seus submódulos no commit `c94f5ebdcb3c9d1a460ca48e04f9758448f8d518`, preservando as alterações locais. Para trabalhar offline, substitua o comando por `python3 tools/fetch_thirdparty.py --source /caminho/rexglue-sdk` usando um checkout completo dessa versão. Se zstd e zlib do Switch estiverem em um prefixo separado, exporte `LSNX_PORTLIBS` apontando para a pasta que contém `include/` e `lib/`.

## 2. Fornecer sua própria cópia

| Entrada privada | Origem ou função |
| --- | --- |
| `gtav/assets/default.xex` | Executável Xbox 360 da versão compatível |
| `gtav/assets/default.xexp` | Atualização TU27 correspondente |
| `gtav/assets/pausemenu.xml` | XML de pausa original da TU27 em `common:/data/ui/pausemenu.xml`. Preserve os bytes originais, sem reformatar nem usar o XML já modificado |
| `gtav/assets/gtav_icon.jpg` | Opcional. Sem ícone próprio a ferramenta usa o ícone padrão da libnx |
| Dados instalados do jogo e da atualização | Necessários em tempo de execução. Veja a estrutura do cartão no final |

A preparação pressupõe que você já tenha esses arquivos acessíveis. O projeto não fornece extrator de imagens de disco nem baixa o jogo. Confira os dois executáveis com `python3 tools/prepare.py --inputs`. Seus hashes de referência ficam em [prepare.py](../tools/prepare.py). O comando também grava o mapa de partições antes da geração.

```bash
bash tools/codegen.sh
```

Esse comando compila o utilitário ReXGlue a partir do SDK incluído, executa o gerador no diretório `gtav/` e prepara as alterações. Se já compilou **este SDK**, use `REXGLUE=/caminho/absoluto/rexglue bash tools/codegen.sh`. O gerador oficial sem as extensões deste projeto pode produzir fontes diferentes.

### O que acontece na preparação

- [partition.json](../tools/overrides/partition.json) fixa a distribuição de endereços entre as 388 unidades. Não contém os corpos das funções.
- [units.json](../tools/overrides/units.json) descreve os ajustes do port por unidade. Os trechos reaproveitados são lidos das fontes locais. As 92 unidades alteradas ficam em `gtav/.local/units/`. As demais são compiladas diretamente de `gtav/generated/default/`.
- O adaptador transforma o XML original do usuário e confere o resultado. O novo arquivo fica em `gtav/.local/data/game/jjmenu/pausemenu.xml`.
- Em caso de incompatibilidade, confira os arquivos TU27, o SDK, o manifesto, a partição e os finais de linha. Guarde uma cópia do diretório gerado antes de refazê-lo. Não desative a verificação de hash para forçar a aceitação de unidades diferentes.

Para mexer nos menus e no renderizador, edite `gtav/src/`. Alterações feitas diretamente em `.local/` serão substituídas na preparação. Os registros de `edits` usam índice de linha inicial, quantidade removida e lista de reposições. Cada reposição pode ser texto novo, índice de linha da fonte, recorte com prefixo e sufixo ou referência a um intervalo de outra unidade. Se criar uma adaptação nova, revise o resultado local antes de registrar um novo hash de saída.

## 3. Preparar shaders

O compilador DXC é uma dependência externa. Os comandos abaixo usam a disposição do repositório dxc-bin. Para uma cópia local já instalada, aponte `DXC` para o executável correspondente e ajuste o caminho de bibliotecas. Para compilar o XenosRecomp também é necessária a árvore de cabeçalhos, bibliotecas e CMake de dxc-bin.

```bash
git clone https://github.com/renderbag/dxc-bin.git thirdparty/XenosRecomp/thirdparty/dxc-bin
export DXC="$PWD/thirdparty/XenosRecomp/thirdparty/dxc-bin/bin/x64/dxc-linux"
export LD_LIBRARY_PATH="$PWD/thirdparty/XenosRecomp/thirdparty/dxc-bin/lib/x64:${LD_LIBRARY_PATH:-}"
export UAM="$DEVKITPRO/tools/bin/uam"
python3 tools/native_shaders.py
```

O script recompila os 25 programas do renderizador, os filtros, as variações de inverno e os cabeçalhos DXC. Para compilar a NRO, isso basta na parte de shaders. **Para jogar também é necessário um `shaders.pack` pessoal compatível.** Se já usa o pacote da sua instalação 2.0.0, conserve-o no cartão e siga para a seção 4.

Para reconstruir o pacote localmente, forneça um conjunto de shaders da sua cópia em `build/mac/shader_cache/`, nos arquivos `vs_*.bin` e `ps_*.bin` do formato XenosRecomp. Os dois executáveis da seção 2 sozinhos não fornecem esse conjunto. Use `spirv-cross` e um uam compatível com os shaders de jogo. A ferramenta [build_uam.sh](../tools/switch/build_uam.sh) é uma opção para a variante de escalonamento renut com a imagem Docker de desenvolvimento. Ajuste `UAM` para o executável escolhido.

```bash
bash tools/game_shaders.sh
```

O fluxo compila XenosRecomp, traduz os programas, adiciona os shaders do port e cria `build/deko3d/shaders.pack`. Um cache incompleto produz cobertura incompleta mesmo sem erros do compilador. A referência 2.0.0 tem 5.532 entradas, incluindo 48 marcadores. Mantenha uma cópia do pacote anterior até testar o novo.

## Geração de quadros opcional

Sem recursos LSFG, o port pode ser compilado e iniciado sem geração. Para habilitá-la, use Node.js 22+, a sua própria `Lossless.dll` compatível e o preparador `installer/wasm/lsfgprep-bundle.js` do [blacklight_reswitch](https://github.com/lemasterxar5/blacklight_reswitch). Use somente um preparador de procedência confiável. Guarde os dois arquivos em `.private/` na raiz.

```bash
node tools/lsfg_prepare.mjs .private/lsfgprep-bundle.js .private/Lossless.dll .private/lsfg
python3 gtav/src/native/fg/embed.py build/lsfg-check/lsfg_local.inc --root .private/lsfg
```

Cada pasta, `Performance/` e `Quality/`, precisa de `manifest.bin` e 25 módulos de `00.dksh` até `24.dksh`. A validação confere o formato, o tamanho e a integridade dos módulos. Não copie a DLL do Windows para o Switch.

- **Cache no cartão**. Mantenha o modo de compilação padrão e copie as duas pastas para `sdmc:/config/lsfg/Cache/Deko3D/`. O manifesto de Performance, por exemplo, deve estar em `sdmc:/config/lsfg/Cache/Deko3D/Performance/manifest.bin`.
- **Cache embutido para uso pessoal**. Antes de compilar, execute `export LOSSANTOS_LSFG_ROOT="$PWD/.private/lsfg"`. Para voltar ao modo externo, execute `unset LOSSANTOS_LSFG_ROOT`. Uma NRO com esses recursos contém dados privados.

Na aba Gráficos, selecione o modo desejado, salve com **Y** e reinicie. Se a opção ficar indisponível, confira a estrutura e os manifestos. Consulte o [manual dos perfis](PERFIS.md) para saber quais modos cada TOML solicita.

## 4. Compilar e instalar localmente

```bash
bash tools/build.sh --configure
bash tools/build.sh
```

O primeiro comando configura o projeto para Switch. O segundo executa a compilação e o empacotamento. O padrão é Release com coleta de PGO desligada. Não é preciso um perfil de treinamento. O resultado esperado é `build/nx/lossantos-nx.nro`. Se houver pouco espaço ou memória durante a compilação, reduza `JOBS` e use um volume com espaço para as dependências e os arquivos intermediários.

| Origem | Destino sob `sdmc:/switch/lossantos-nx/` |
| --- | --- |
| `build/nx/lossantos-nx.nro` | `lossantos-nx.nro` |
| Os três arquivos de `perfis/` | `perfis/` |
| `gtav/.local/data/game/jjmenu/pausemenu.xml` | `data/game/jjmenu/pausemenu.xml` |
| Seu pacote de shaders | `shaders.pack` |
| Dados pessoais de instalação Xbox 360 | `data/game/`, preservando a estrutura original, e `data/update/update.rpf` para a atualização |
| Avisos e licenças em `licencas/` | Mantenha os avisos junto do seu pacote |

Não substitua a pasta `data/users/` nem o arquivo `lossantos-nx.cfg` ao atualizar. O port cria os dados de cada usuário ao executar. A pasta de fontes não deve ser copiada inteira para o cartão.

## Antes de compartilhar código

Trabalhe em um clone privado e revise a lista de arquivos com `git status --short` e `git diff --cached --stat`. Faça o pacote a partir de arquivos revisados e versionados. Evite compactar o diretório onde compilou. O inventário da distribuição original serve para conferir uma extração limpa da versão 2.0.0. Ele deixa de coincidir depois das suas alterações.
