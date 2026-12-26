# Perfis gráficos • lossantos-nx 2.0.0

Comece pelo **Equilíbrio**. Se dirigir por áreas movimentadas ficar pesado, experimente **Performance**. Para ver mais vegetação e detalhes a distância, escolha **Qualidade**. Os números de FPS na tabela são limites configurados. O resultado varia conforme a cena, os clocks e os recursos disponíveis.

| Parâmetro do TOML | [Performance](../perfis/Performance.toml) | [Equilíbrio](../perfis/Equilibrio.toml) | [Qualidade](../perfis/Qualidade.toml) |
| --- | ---: | ---: | ---: |
| Resolução interna de referência no portátil | 448 × 252 | 896 × 504 | 1152 × 648 |
| Altura configurada para TV | 504p | 648p | 720p |
| Resolução dinâmica | Desligada | Conservadora | Conservadora |
| Escalonamento | Bilinear leve | FSR leve | FSR completo |
| FPS do jogo, limite | 30 | 30 | 25 |
| Geração de quadros solicitada | Performance | Performance | Desligada |
| Pedestres | 10% | 40% | 75% |
| Densidade de veículos | 25% | 50% | 50% |
| Distância de detalhe | 35% | 75% | 100% |
| Reflexos | Não | Sim | Sim |
| Grama e sombras de luzes | Não | Não | Sim |
| Suavização posterior | Desligada | Desligada | FXAA |

O valor de densidade de veículos é independente de `gtav_ambient_traffic`, que vem desativado nos três arquivos. Ele não garante essa porcentagem de carros na tela. A escala do portátil toma 1280 × 720 como referência. A altura de TV é a da cena em modo dock. A resolução dinâmica pode reduzir a resolução efetiva durante o jogo.

## Escolher e guardar

1. Coloque os arquivos TOML diretamente em `sdmc:/switch/lossantos-nx/perfis/`. O nome de arquivo de Equilíbrio é `Equilibrio.toml`, sem acento.
2. No seletor, use esquerda e direita para alternar entre perfil e idioma. Use cima e baixo para escolher. **A** inicia com a seleção atual.
3. Para definir perfil e idioma como padrão, segure **ZL + ZR por 10 segundos** no seletor. Na próxima abertura, para voltar ao seletor, segure os dois no mesmo controle durante a tela inicial de três segundos. Esse gesto remove a preferência padrão e mantém seus saves.
4. Após 20 inicializações automáticas, o seletor volta para revisão. Se o arquivo padrão for removido ou ficar inválido, escolha um perfil disponível.

## Alterar pelo menu de pausa

Em **Gráficos**, altere os valores com esquerda e direita. **Y** salva. **B** volta e pode abrir uma confirmação para descartar mudanças. Segure **ZR** para restaurar os ajustes do perfil e confirme a gravação com **Y**. Para conferir o resultado completo, reinicie o port com o mesmo perfil.

Os ajustes salvos ficam em `perfis/.pause-overrides/<nome>.toml`. Eles prevalecem sobre os valores correspondentes do perfil. Se editar o arquivo base e nada mudar, restaure os ajustes no menu ou, com o jogo fechado, guarde em outra pasta o arquivo de substituições desse perfil e seu eventual `.bak`. O arquivo `perfis/.gtav-startup-default` guarda a seleção padrão. O arquivo global `lossantos-nx.cfg` também mantém preferências de controles, giroscópio e modificadores.

## Criar uma variação sem perder o original

Duplique `Equilibrio.toml` como `MeuPerfil.toml` na mesma pasta, com o jogo fechado. Edite chaves existentes em UTF-8, preserve os tipos de dados e use ponto decimal. Não repita uma chave no mesmo arquivo. O leitor aceita arquivos regulares de até 256 KiB. O seletor valida as opções antes de iniciar.

Para experimentar 25 FPS sem geração, substitua estas duas linhas na cópia.

```toml
gtav_fps_limit = 25
gtav_lsfg_mode = 0
```

| Chave | Valores úteis |
| --- | --- |
| `gtav_native_render_scale` | 0.35, 0.5, 0.55, 0.6, 0.7, 0.75, 0.8, 0.9 ou 1 |
| `gtav_tv_height` | 504, 648, 720, 900 ou 1080 |
| `gtav_native_dynamic_resolution` | 0 desliga, 1 conservadora, 2 agressiva |
| `gtav_fps_limit` | De 10 a 60 em passos de 5. Com geração ativa o menu limita a 30 FPS de base |
| `gtav_lsfg_mode` | 0 desliga, 1 Performance, 2 Qualidade. Os dois últimos exigem recursos locais válidos |
| `gtav_post_aa` | 0 desliga, 1 FXAA, 2 SMAA. MSAA 2× usa outra chave |
| `gtav_subtitle_size`, `gtav_radar_size` | −1 herda o valor global, 0 normal, 1 grande, 2 extra grande |
| `gtav_rumble_strength` | −1 herda o valor global, 0 desliga, 1 a 10 ajustam de 10% a 100% |

**+ e − juntos** alternam o contador. O indicador FPS mede o ritmo do jogo. Com geração ativa, FPS G mostra a apresentação com quadros adicionais. Para comparar perfis, percorra a mesma rota com o mesmo horário, clima, modificadores e clocks. Compare primeiro o FPS de base e a frequência das travadas.
