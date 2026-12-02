# Briefing — Tela de inventário e itens (Etapa 2.2)

Status: **estrutura aprovada (2026-12-02)**: visual rústico e simples, simulando uma mochila de verdade (alças, aba com fivela, corpo de lona, bolso com o peso). Detalhes de arte ficam para depois. Artifact: https://claude.ai/artifact/JGpVjHdBdT6mWDhMXnGsiD

## 1. Tela de inventário (abre com Tab)

**Comportamento**
- Abre com Tab e fecha com Tab ou Esc. Com ela aberta, aparece o mouse e a câmera para de girar. O personagem **continua no mundo**: zumbis não esperam.
- Grid de **6 colunas x 4 linhas** (24 slots). Cada slot mostra o ícone, a quantidade no canto inferior direito e uma borda sutil.
- **Arrastar** um item para outro slot: se for o mesmo item, junta; se for diferente, troca de lugar.
- **Clique direito** no item: menu com *Usar* / *Largar 1* / *Largar tudo*.
- **Passar o mouse** em cima: dica com nome, peso unitário, peso total e efeito (ex.: "+35 fome").
- Embaixo do grid fica a **barra de peso** com 3 cores: verde até 60%, amarela de 60 a 90%, vermelha acima de 90% (as faixas entram em vigor no passo 2.3).

**Estilo proposto**
- Clima "sobrevivência gaúcha / caseiro": fundo de **couro escuro ou lona** semitransparente, bordas de **costura**, sem neon.
- Tipografia simples e legível (sem serifa), em branco-gelo sobre o fundo escuro.
- Posição: centro-esquerda da tela, ocupando ~40% da largura. As barras de vida e stamina continuam visíveis.

```
┌──────────── MOCHILA ────────────┐
│ [🥫5] [💧3] [🩹10] [ ] [ ] [ ]  │
│ [🪨4] [ ] [ ] [ ] [ ] [ ]       │
│ [ ] [ ] [ ] [ ] [ ] [ ]         │
│ [ ] [ ] [ ] [ ] [ ] [ ]         │
│ Peso ███████░░░░░  12.4 / 30 kg │
└─────────────────────────────────┘
```

## 2. Ícones dos itens (64x64)
| Item | Ícone sugerido |
|---|---|
| Lata de feijão | lata amassada com rótulo laranja desbotado |
| Garrafa de água | garrafa PET pela metade |
| Bandagem | rolo de atadura com mancha |
| Pedra | pedra cinza simples |

Estilo: pintado à mão, levemente sujo, fundo transparente.

## 3. Itens no chão (modelos 3D)
- Hoje cada item é uma forma geométrica colorida (provisório).
- Proposta: modelos *low-poly* realistas e simples, com o mesmo visual dos ícones.
- Pode ter um **brilho suave** para achar o item no chão. A ideia é ligar o brilho só quando você olha para o item, para não tirar o clima.

## 4. Aviso de interação
- Hoje aparece o texto "[E] Pegar Lata de feijão" um pouco abaixo da mira.
- Proposta: o mesmo texto com a tecla dentro de uma caixinha (**[E]**) e o nome do item em negrito.

## Decisões para você
1. Estilo couro/lona escuro: aprova ou prefere outro (ex.: prancheta, caderno, minimalista)?
2. Menu de clique direito ou só atalhos (clique duplo = usar, arrastar para fora = largar)?
3. Brilho nos itens do chão: sim (só ao olhar), sempre, ou nunca?
4. Ícones e modelos: vamos buscar assets prontos (Fab/Marketplace gratuitos) ou você quer fazer/encomendar?
