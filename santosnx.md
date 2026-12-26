# lossantos-nx 2.0.0

**JJ (João)** · Código-fonte para Nintendo Switch · [Compilação](docs/COMPILACAO.md) · [Perfis gráficos](docs/PERFIS.md) · [Licenças e créditos](THIRD_PARTY_NOTICES.md)

Este repositório contém o código do port, as adaptações do SDK, o renderizador deko3d, os menus, os controles, os modificadores e três perfis gráficos. Para gerar uma NRO pessoal, use os arquivos da sua cópia de GTA V para Xbox 360 com a atualização TU27. A geração de quadros é opcional e requer uma cópia própria do Lossless Scaling.

**O que baixar depende do objetivo.** Para editar os perfis, abra [perfis/](perfis/). Para trabalhar no código, extraia a árvore inteira em um diretório Linux ou WSL2 e leia o [guia de compilação](docs/COMPILACAO.md). O ZIP de fontes não é um pacote de instalação para o cartão SD.

## O que há na versão 2.0.0

Ao abrir o port, escolha um perfil gráfico e um idioma. No jogo, o menu de pausa reúne os ajustes gráficos, os cheats, as conquistas da história e os modificadores de mundo. Os controles de movimento ficam junto das opções de controle do jogo.

| Recurso | Conteúdo disponível |
| --- | --- |
| Inicialização | 3 perfis oficiais, 12 idiomas e seleção padrão opcional |
| Configurações → Controles | Inversão dos controles e 4 ajustes de giroscópio |
| Gráficos | 20 ajustes de imagem, desempenho, acessibilidade e mundo |
| Cheats | 35 opções, incluindo um seletor de 75 modelos e cinco valores de dinheiro |
| Conquistas | 32 conquistas do modo história, com filtro e progresso |
| Mods | 14 modificadores selecionáveis, um por sessão |
| Monitoramento | **+ e − juntos** mostram ou escondem o contador de FPS |

## Perfis e desempenho no Switch

**Equilíbrio** é o ponto de partida para explorar a cidade. **Performance** reduz a resolução e a quantidade de detalhes para priorizar a fluidez. **Qualidade** privilegia vegetação, sombras de luzes e nitidez a distância.

| Perfil | FPS de base aproximados | Origem do valor | Limite no TOML | Portátil¹ | TV¹ | Filtro | Geração solicitada |
| --- | ---: | --- | ---: | ---: | ---: | --- | --- |
| [Performance](perfis/Performance.toml) | 22–25 | Observação informal durante o jogo | 30 | 448 × 252 | 504p | Bilinear leve | Performance |
| [Equilíbrio](perfis/Equilibrio.toml) | 19–20 | Observação informal durante o jogo | 30 | 896 × 504 | 648p | FSR leve | Performance |
| [Qualidade](perfis/Qualidade.toml) | cerca de 15, com possíveis quedas a 13 | Estimativa do autor, ainda sem teste deste perfil | 25 | 1152 × 648 | 720p | FSR completo | Desligada |

¹ Resoluções internas de referência. A resolução dinâmica conservadora pode reduzir a resolução efetiva em Equilíbrio e Qualidade. Performance usa resolução fixa.

As faixas descrevem a experiência relatada pelo autor. Faltam medições numa rota idêntica sem mods, com o mesmo clima e os mesmos clocks. Elas não estabelecem uma média, uma mínima garantida ou uma comparação controlada entre os perfis. A quantidade de veículos, a iluminação, a velocidade de deslocamento e os mods ativos também afetam o resultado.

**Como ler o contador.** A linha **FPS** indica o ritmo do jogo. Com geração ativa, **FPS G** mostra o ritmo de apresentação, incluindo quadros intermediários. A interpolação pode aproximar a apresentação do dobro da taxa de base. O custo de gerar cada quadro e o tempo disponível para exibi-lo alteram essa proporção. A simulação e a resposta dos controles continuam dependentes dos quadros de base. Não há medições comparáveis de FPS G para publicar nesta versão.

Para medir novamente, use a mesma gravação, rota e hora do jogo. Registre perfil, modo portátil ou TV, clocks, mods, geração e duração. Compare primeiro com os mods e a geração desligados, depois repita mudando uma opção por vez. Registre as quedas breves separadamente da taxa habitual.

## Da primeira abertura ao menu de pausa

### Perfil e idioma

Com **←/→**, alterne entre as colunas de perfil e idioma. Com **↑/↓**, escolha uma opção. **A** inicia o jogo. Para memorizar a combinação, segure **ZL + ZR por 10 segundos** no seletor. Com um padrão salvo, segure **ZL + ZR** no mesmo controle durante a tela inicial de três segundos para retornar ao seletor. Depois de 20 inicializações automáticas, o seletor reaparece para revisão.

Os idiomas do seletor são português do Brasil, inglês, japonês, alemão, francês, espanhol, italiano, coreano, chinês tradicional, chinês simplificado, polonês e russo.

### Configurações → Controles

A opção **Inverter controles** alterna entre Normal e Invertido com **A**. O giroscópio começa desligado. É possível ativá-lo somente ao mirar ou mantê-lo sempre ativo. A sensibilidade vai de 1 a 10 e começa em 5. Os eixos horizontal e vertical têm inversões independentes. As preferências globais ficam em `lossantos-nx.cfg`.

### Gráficos

Selecione um item e use **←/→**. **Y** salva as mudanças no perfil atual. **B** volta e pode pedir confirmação se houver mudanças pendentes. Segure **ZR** para recuperar os valores do perfil e salve com **Y**. Reinicie o port para aplicar todos os ajustes.

| Grupo | Opções do menu |
| --- | --- |
| Imagem · 5 | Resolução portátil, resolução na TV, modo de imagem, suavização de bordas e resolução dinâmica |
| Fluidez · 2 | Limite de FPS e geração de quadros |
| Interface e controle · 3 | Tamanho das legendas, tamanho do radar e vibração HD |
| População · 4 | Pedestres, tráfego, densidade de veículos e distância da população |
| Cenário · 6 | Distância de visão, veículos distantes, grama, detalhes do terreno, sombras de luzes e reflexos |

- **Imagem.** Nativo, FSR, bilinear e MAKO. Os filtros FSR e bilinear têm variantes leve, média e completa. A suavização oferece desligada, FXAA, SMAA ou MSAA 2×. A resolução dinâmica pode ficar desligada, conservadora ou agressiva.
- **Fluidez.** O limite vai de 10 a 60 FPS em passos de 5. Com geração ativa, o teto de base é 30. O gerador tem os modos Performance e Qualidade e depende dos recursos locais descritos no [guia de compilação](docs/COMPILACAO.md#geração-de-quadros-opcional).
- **Acessibilidade.** Legendas e radar têm tamanho normal, grande ou extra grande. O radar é o minimapa. A intensidade da vibração vai de desligada a 100% em passos de 10%.
- **Preferências.** Os ajustes individuais em `perfis/.pause-overrides/` têm prioridade sobre o TOML do perfil. Leia o [manual dos perfis](docs/PERFIS.md) antes de editar as opções avançadas.

### Cheats

Use **←/→** nas linhas com alternativas e confirme com **A**. Cada confirmação entra em uma fila com capacidade para 64 pedidos. Depois de retomar o jogo, os pedidos seguem na ordem de entrada, sujeitos às restrições da situação atual. A fila guarda cada escolha, inclusive repetições.

| Grupo | Opções |
| --- | --- |
| Primeiras três linhas | Trocar personagem entre 75 modelos, voltar ao protagonista e adicionar dinheiro ao personagem da história |
| Proteção e equipamento | Invencibilidade por cinco minutos, vida e colete no máximo, armas e munição, recarregar habilidade especial, invisibilidade reversível e paraquedas |
| Polícia e combate | Diminuir ou aumentar o nível de procurado, mira em câmera lenta, munição explosiva, balas incendiárias e golpes explosivos |
| Movimento | Superpulo, corrida rápida, nado rápido, queda livre e modo bêbado |
| Ambiente e física | Mudar clima, câmera lenta, gravidade lunar e carros escorregadios |
| Veículos | Buzzard, Comet, Sanchez, Trashmaster, limusine, avião de acrobacias, Caddy, Rapid GT, Duster, PCJ-600 e BMX |

**Adicionar dinheiro** oferece $ 100, $ 1.000, $ 10.000, $ 100.000 e $ 1.000.000 por confirmação. Durante Possessão, as duas primeiras linhas ficam bloqueadas para que a troca e o retorno ocorram pelas regras do mod.

### Conquistas

A aba exibe o progresso de 32 conquistas da campanha, com ícones, descrições e indicação de desbloqueio. **X** alterna entre todas, desbloqueadas e bloqueadas. A lista é exclusiva do modo história.

### Mods

**Autoria dos 14 mods.** JJ (João) desenvolveu para o Los Santos NX as mecânicas e o código que implementam os 14 modificadores disponíveis nesta versão. Eles usam funções nativas do GTA V e a infraestrutura do port. O código dos mods é distribuído sob a [GNU GPL v3](LICENSE). Os direitos sobre o jogo original e os componentes de terceiros permanecem com seus respectivos titulares. Consulte os [créditos e licenças](THIRD_PARTY_NOTICES.md).

Selecione um modificador e pressione **A**. Para trocar, desligue primeiro o que está selecionado e então escolha o próximo. Reinicie o jogo para aplicar a escolha. Confira **Nesta sessão** para saber qual efeito está em uso. Os mods foram projetados para exploração livre e são suspensos em missões e cenas da história.

| Mod | O que muda | Como experimentar |
| --- | --- | --- |
| Inverno permanente | Mantém uma nevasca com céu encoberto e tratamento de brilho no exterior. | Compare a cidade de dia e à noite, especialmente perto de postes. |
| Gravidade lunar | Reduz a gravidade do mundo. | Pule a pé e depois passe por uma rampa com um veículo. |
| Super-humano | Dá invencibilidade, acelera corrida e nado e aumenta a força dos golpes. | Experimente correr, nadar e lutar corpo a corpo. |
| Apagão | Leva a cidade à meia-noite, apaga luzes artificiais e provoca reações de pânico. | Observe os pedestres e o trânsito em uma avenida. |
| Guarda-costas | Um aliado marcado em azul procura o jogador, acompanha o trajeto e o protege. Outro pode assumir se ele morrer. | Aguarde a chegada do aliado. Ele tenta acompanhar o jogador também em veículos. |
| Chuva de meteoros | Rochas em chamas atravessam o céu em diagonal, giram e explodem no impacto. | Vá a uma área aberta e observe o chão depois da queda. |
| Guerra civil | Grupos armados entram em confronto nas ruas. | Procure uma região com muitos pedestres. |
| Tsunami | Eleva a água para a cota de 90 metros nas áreas externas. | Procure terreno alto ou prepare-se para nadar. |
| Polícia Corrupta | Policiais atacam civis e o jogador pode receber duas estrelas de procurado. | Observe as patrulhas e acompanhe o nível de procurado. |
| Veículos Explosivos | Uma colisão detectada pode provocar explosão imediata, inclusive em veículos leves. | Mantenha distância do trânsito se quiser sobreviver a uma batida. |
| Chuva de Veículos | Sorteia veículos e os derruba do céu, de motos a aeronaves. | Deixe espaço para desviar e olhe para cima. |
| Telecinese | Permite erguer e lançar alvos próximos, incluindo objetos, pessoas e veículos. | Segure **ZL** para capturar, use **ZR** para lançar ou solte **ZL** para largar. |
| Cabeça Premiada | Um caçador armado, marcado em vermelho, persegue o jogador a pé ou de veículo. | Acompanhe o ponto vermelho no radar ao mudar de bairro. |
| Possessão | Transfere o controle para outro corpo. O corpo original fica marcado em azul. | Mire em um alvo válido e pressione **A**. Em veículos, o alvo é o motorista ou piloto. Perto do corpo original, use **ZL + A** para voltar. A morte do hospedeiro leva ao retorno pelo hospital. |

A lista segue [os identificadores selecionáveis](gtav/src/mod_state.h). Fúria no Trânsito e Cidade dos Animais conservam identificadores e textos antigos por compatibilidade. Ambos ficam fora do catálogo jogável da versão 2.0.0.

## Referências para conferir a versão

- [Catálogo de personagens](gtav/src/pause_character_catalog.h), [fila de cheats](gtav/src/pause_content.h) e [nomes dos cheats](gtav/src/pause_cheat_labels.h).
- [Regras dos mods](gtav/src/mod_effects.inl), [acompanhantes, caçador e possessão](gtav/src/mod_persistent.inl) e [painel de mods](gtav/src/mod_panel.h).
- [Preferências do giroscópio](gtav/src/gyro_settings.h), [idiomas](gtav/src/startup_strings.h) e [configurações do menu](gtav/src/pause_menu_models.cpp).

## Conferir o pacote antes de compilar

Na raiz de uma extração limpa, antes de adicionar dependências ou arquivos pessoais, confira os arquivos com Python 3.11 ou superior.

```bash
python3 tools/check_public.py
```

O verificador compara os arquivos com [SHA256SUMS](SHA256SUMS), lê os três TOMLs e procura tipos de arquivo que não devem integrar a distribuição. Alterações locais, novos arquivos ou conversões de fim de linha podem invalidar o inventário.

## Onde trabalhar

| Área | Caminho |
| --- | --- |
| Seletor de perfil e idioma | [startup_profile.cpp](gtav/src/startup_profile.cpp) e [startup_ui_switch.cpp](gtav/src/startup_ui_switch.cpp) |
| Opções, valores e salvamento | [pause_menu_models.cpp](gtav/src/pause_menu_models.cpp) |
| Joysticks e giroscópio | [driver do Switch](sdk/src/input/switch/) e [controles](gtav/src/buttons/) |
| Cheats, modificadores e conquistas | [gtav_cheats.cpp](gtav/src/gtav_cheats.cpp), [mod_effects.inl](gtav/src/mod_effects.inl) e [story_awards.h](gtav/src/story_awards.h) |
| Renderização e geração de quadros | [native/](gtav/src/native/), [fg/](gtav/src/native/fg/) e [Plume](thirdparty/plume/) |
| SDK e geração de código | [sdk/](sdk/), [manifesto TU27](gtav/gtav_manifest.toml) e [preparação](tools/prepare.py) |

## O que manter em ambiente privado

As imagens dos discos, os arquivos instalados, a atualização, o XML original do menu, os shaders do jogo e as unidades C++ traduzidas devem permanecer no PC de cada usuário. O mesmo vale para a DLL, os caches do gerador, a NRO compilada, dados de usuário, relatórios de falhas e capturas. O arquivo [.gitignore](.gitignore) cobre os caminhos de trabalho previstos. Revise também os arquivos preparados para cada commit.

A distribuição contém apenas o código de integração do gerador. O modo padrão de compilação deixa seus recursos fora da NRO. Veja [as opções de uso local](docs/COMPILACAO.md#geração-de-quadros-opcional).

## Origem e créditos

Adaptações sobre [GTAV-NX](https://github.com/LoLrD/gtav-nx), com ReXGlue e contribuições de outros projetos. Consulte [LICENSE](LICENSE), [avisos adicionais](licencas/NOTICE-NX.txt), [SDK](sdk/LICENSE) e [runtime de geração](gtav/src/native/fg/LICENSE). Projeto independente, sem afiliação com os titulares do jogo ou do hardware.
