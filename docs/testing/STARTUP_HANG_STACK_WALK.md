# Travamento na abertura: a leitura da pilha entrava em laço

**Corrigido em 02/01/2027** em `offline/native/build-native.ps1` (`--no-rosegment`). Nenhum código do jogo ou do bridge mudou.

## Sintoma

Com o perfil do jogador e a progressão juntos (`943cfb4`), o jogo travava ao abrir do zero no package normal: UnityMain em 100%, log parado em `Class .WeaponBehaviourManager`. Desligar a linha que acrescentava os retratos às tabelas fazia abrir. Só os retratos, só os nomes ou só a carga da tabela também abriam: a linha era o gatilho, não a causa.

## Causa

1. `WeaponBehaviourManager.OnInstanceCreate` lê arquivos com o `BinaryFormatter` do .NET, que pergunta quem o chamou para cada tipo. O IL2CPP responde percorrendo a pilha com o leitor da Unity (`libunity.so`, `0x68a2c0`).
2. Esse leitor usa a posição do código **no arquivo** como se fosse a posição **na memória**. Na nossa biblioteca havia 0x4000 de diferença, porque o lld separa dados e código em segmentos. Ele consultava os dados de pilha de outra função nossa.
3. Quase sempre o dado errado encerrava o percurso. Nesta build, a consulta caía 8 bytes depois do início de uma função, onde a regra é "some 64 à pilha e mantenha o endereço". O endereço não mudava e o percurso não acabava.

Qualquer mudança de código desloca as funções, e por isso o defeito aparecia e sumia. A v3.2.1 tem o mesmo layout: abriu em todos os testes, mas o risco existia nela e em toda build anterior feita assim.

## Correção

`-Wl,--no-rosegment` põe o código num segmento que começa em 0 no arquivo e na memória, como em `libunity.so`. `build-native.ps1` confere isso depois de compilar e recusa a biblioteca se houver diferença.

## Validação (BlueStacks, instalação limpa do package normal)

| Versão | Resultado |
|---|---|
| `943cfb4`, antes | travou em 5 de 5 |
| `943cfb4` só com o layout novo | abriu em 9 de 9; quatro medidas, de 8,4 a 8,9 s |
| `main` com o layout novo | 4 de 4, de 8,4 a 9,5 s; herói escolhido, Home, perfil e segunda abertura; 125 hooks |
| APK `v3.2.1-lab-perfil1` | instalação limpa e atualização por cima da v3.2.1: abre, mantém o herói escolhido e mostra o perfil |
| Cópia de teste da mesma versão | `test_profile.py`, `test_heroes.py` e `test_first_hero.py` (4005) certos |

**Não testado:** celular. O laço foi visto pelos registradores do leitor: pilha sempre crescendo, endereço fixo.

**Para investigar algo parecido:** um sinal para a UnityMain, tratado no bridge, mostra a pilha mesmo sem root. Armar o sinal longe do ponto suspeito: perto dele, o código desloca e o defeito some.
