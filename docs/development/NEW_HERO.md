# Criar um herói novo

Roteiro tirado do Robin (4004) e do Mago das Sombras (4005). O que eles são e o que foi testado está em [HERO_ROBIN](../testing/HERO_ROBIN.md) e [HERO_MAGE](../testing/HERO_MAGE.md); aqui está como fazer o próximo.

## O que decidir primeiro

| Decisão | Limite |
|---|---|
| Aparência | A malha precisa usar os 49 ossos do herói 1001 (`kinjia`), na mesma ordem. O jogo não tem `set_bones` nem `set_boneWeights`. Todas as animações são as do 1001: corpo parecido com o dele (quatro patas, cauda, orelhas) funciona; corpo muito diferente deforma |
| Habilidade | Reaproveitar um grupo de disparo de arma que já existe (`WeaponBehaviourManager`) e `BuffCfg` existentes. Um efeito visual ou comportamento que o jogo não tem é outro trabalho |
| Textos | Nome, frase, fragmento, oito talentos e bônus de nível, nas 16 línguas |
| Arte | Cartão 256×256, fragmento e oito ícones de estrela |
| Direitos | O jogo é publicado no GitHub. Personagem, desenho ou modelo de terceiros precisa de autorização; uma referência serve de inspiração para um desenho próprio |

## Peças

1. **Dados** (`make_robin_data.py`): copiar linhas reais das tabelas da 1.9.1 e mudar só os campos necessários: `Item`, `HeroCfg`, `HeroStarCfg`, `HeroGiftsCfg`, `HeroTalentCfg`, `SkillEditorCfg`, `BuffCfg`, `Language`. O script recusa IDs já usados. Próximos livres no padrão: herói 4006, fragmento 704006, grupo de talentos 400601.
2. **`HeroShow`:** o Robin usa a linha 1003, que sobrou no jogo. Um herói sem linha própria precisa de uma nova e de duas em `ResourceCfg`, como o Mago.
3. **Modelo** (`make_robin_model.py`): malha, texturas de cor e de luz, e a tabela que liga os ossos sem equivalente ao osso que devem seguir. `--preview` mostra a pose sem abrir o jogo.
4. **Arte** (`make_robin_art.py`): `--sheet` mostra a prancha.
5. **Execução** (`extra_heroes_runtime.h`): entrada nas tabelas, conferência, modelo, cartão e ícones.
6. **Backup** (`build_backup_catalog.py`): regenerar `BackupCatalog.java` e atualizar `backup_items.h`, senão o Backup recusa o save.
7. **Fragmentos:** a lista de heróis em `offline_bridge.cpp` decide quem recebe os das vitórias.
8. **Testes:** `hero_fragments_test.cpp`, `BackupStoreTest.java`, a checagem `robin_data`, e um save em `make_god_save.py`.

## O que a execução já resolve e o que ainda limita

`extra_heroes_runtime.h` serve uma lista (`kExtraHeroes`): um herói novo é uma linha com IDs, nome dos arquivos, cartão, tiro original a copiar, efeito e brilho na pista.

- **A barra está cheia:** `heroItem4` é do Robin e `heroItem5`, do Mago. A fila já arrasta para o lado; o sexto herói exige criar o cartão.
- Os heróis novos entram todos ou nenhum.
- "Caminho do Herói" (Conquistas) conta só os três heróis originais.

## Modelo novo sem programa de 3D

O Mago foi feito por script a partir de quatro vistas desenhadas sobre o corpo do Robin: corpo e movimentos reaproveitados, roupas modeladas, pintura projetada ([mage/README](source-art/mage/README.md)). Para repetir, dar ao gerador de imagens as quatro vistas de um herói do jogo (`make_robin_model.py --preview`) e pedir o novo personagem na mesma pose e contorno.

## O herói em 3D nas páginas HTML

A escolha do primeiro herói mostra cada um em 3D, parado. Para incluir o novo: [HERO_3D_PAGES](HERO_3D_PAGES.md#acrescentar-um-herói).

## Erros que já custaram tempo

- **Entrada repetida no gancho.** `UISprite.set_atlas` chama `set_spriteName` por dentro. Um gancho que chama o jogo pode ser chamado de volta: não guardar iterador nem referência de mapa durante a chamada. Foi a causa dos ícones sumidos e a provável do crash.
- **Olhar também os outros heróis.** O defeito dos ícones aparecia no herói seguinte, não no Robin. Testar alternando entre todos, em todas as abas.
- **`effect_target`:** 0 vale só para o próprio herói. Com 1, parece valer para todos.
- **Brilho:** o material da tela e o da corrida pedem `_Emission` diferentes.
- **Recursos carregados por nós** precisam de `DontUnloadUnusedAsset`; a troca de cena descarta o resto.
- **Falhar sem perder nada:** montar e conferir tudo antes da primeira mudança; se falhar, abrir sem o herói e não gravar o save.
- **Save sem volta:** depois que o herói entra no save, versões anteriores recusam o backup. Avisar nas notas da versão.

## Conferir antes de entregar

Rodar primeiro `tools/qa/test_heroes.py` ([QA_CHANNEL](QA_CHANNEL.md)), que cobre ícones, evolução, alternância e reinício em menos de dois minutos. O resto da lista ainda é manual.

Bloqueado, obter, selecionar, níveis, estrelas 1 a 8, alternância entre todos os heróis, reinício, Equipamento, corrida, pulo, queda, dano, chefe e resultado, armas na mão, vitória com fragmentos, login com o herói desligado (`-ExtraHeroesOff`), export e import de Backup, e os testes de host com `-Serial`.
