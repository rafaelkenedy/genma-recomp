# Teclado e mouse

A branch `feature/keyboard-mouse-controls` adiciona gameplay por teclado e botões do mouse no Windows e compartilha o esquema com o host Linux. A referência foi a tela **Opções de PC → Configurações de teclado** do Onimusha: Warlords HD instalado localmente, consultada em 08/12/2026. Não foi copiado código nem distribuído nenhum asset dessa versão.

## Comandos

| Ação | Padrão | Entrada Xbox enviada |
| --- | --- | --- |
| Movimento livre | W/S/A/D | analógico esquerdo |
| Movimento tanque / menus | setas | D-pad |
| Ataque | mouse esquerdo | X |
| Preparar arma | mouse direito | LT |
| Bloquear | Espaço | RT |
| Magia | C | Y |
| Absorver almas | V | A |
| Examinar / interagir | B | A |
| Confirmar / cancelar | Enter / Backspace | A / B |
| Start / pausa | P ou Enter | Start |
| Inventário / mapa | I / M | clique do analógico direito / esquerdo |
| Giro rápido | 3 | Black |
| Poder das almas verdes | G | White |
| Mira/alvo: cima/baixo/esquerda/direita | `[`, `/`, `;`, `'` | analógico direito |

O Warlords separa interação de absorção; Genma usa A para ambas, incluindo a confirmação de menus. B, V e Enter são alternativas para o mesmo botão Xbox. O remaster também tem comandos diretos de troca de espada/arco; esta implementação não adiciona essa mecânica ao Genma. As ações seguem o layout **A-TYPE** do jogo original. Alterar o layout dentro do jogo muda o significado dos botões enviados.

Por solicitação do mantenedor, Enter também envia Start, para funcionar na tela **Press Start Button**. B/V confirmam sem enviar Start. O binding `pause_alt` é independente de `confirm`: desassociar `pause_alt` mantém Enter apenas como confirmação.

WASD usa a implementação de controles modernos existente, incluindo retenção de direção nas mudanças de câmera. As setas continuam com prioridade de D-pad. A diagonal do analógico esquerdo é normalizada; direções opostas se cancelam. Ataques, carga, magia, guarda, esquivas e travas continuam sob controle do código nativo do jogo.

## Configuração

No Windows, abrir **F1 → Keyboard and mouse**. Cada ação aceita uma tecla ou botão do mouse, incluindo os laterais Mouse 4/5 e a opção **Unbound**. **Restore keyboard defaults** restaura somente os bindings; **Save** persiste as opções no `settings.toml` usado pelo jogo. F1 e Esc permanecem reservados ao menu de configurações e à confirmação de saída.

O arquivo usa `keyboard_mouse = true` e uma tabela `[keyboard_bindings]`. Valores são IDs estáveis entre Windows e Linux: letras A–Z usam 65–90, números usam 48–57, Backspace 8, Enter 13, Espaço 32, setas esquerda/cima/direita/baixo 37/38/39/40 e botões do mouse 256–260 (esquerdo, direito, meio, Mouse 4, Mouse 5). Left Shift/Ctrl/Alt usam 160/162/164; `;`, `/`, `[` e `'` usam 186/191/219/222. Zero desassocia uma ação; IDs inválidos mantêm o padrão. Os nomes das ações estão em `input::desktop::kIds`.

Exemplo para colocar magia no botão do meio:

```toml
keyboard_mouse = true

[keyboard_bindings]
magic = 258
```

No Linux, editar a configuração antes de abrir o jogo; o host ainda não tem o editor F1. P e Enter enviam Start; Enter também mantém a confirmação, enquanto B/V confirmam sem Start.

## Foco e interface

O host Windows acompanha eventos de teclado/mouse e publica snapshots para a porta 0. Perda de foco limpa o estado; repetição automática não reativa teclas antigas. A captura do mouse permite receber a soltura fora da janela. Entradas ficam neutras durante F1 ou a confirmação de saída, e teclas/botões mantidos precisam ser soltos antes de voltar ao gameplay. O clique que reativa uma janela inativa não vira um ataque. O mouse não fica preso nem passa a girar uma câmera livre.

O controle físico permanece disponível; botões são combinados e o teclado só substitui eixos nos quais há entrada. Os prompts desenhados pelo jogo continuam sendo os de Xbox. O editor F1 mostra as teclas atuais; esta mudança não substitui as texturas dos prompts nem implementa seleção de itens por posição do cursor nos menus nativos.

## Regressão

`tools/test_keyboard_mouse.cpp` exercita a política usada pelos dois hosts: diagonais, direções opostas, integração com a política de movimento moderno, prioridade do D-pad, combinações e alternativas de ações, supressão por foco/menu/desativação, bindings inválidos, botões laterais, mira e coexistência com controle físico. Está integrado ao CTest portátil como `test_keyboard_mouse`.

Validação em 08/12/2026: build Windows LLVM-MinGW e build do runtime Linux concluídas; os 13 testes CTest portáveis passaram. A conferência visual no Windows validou a abertura do F1, a tabela com rolagem e o salvamento dos bindings no arquivo local. O mantenedor confirmou P na tela inicial e pediu Enter como alternativa; a regressão verifica que Enter envia Start e A, enquanto P envia somente Start. Gameplay completo, todas as combinações de menus e comportamento em Linux nativo continuam pendentes de teste manual.
