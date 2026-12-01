# Orientações para agentes

## Projeto

Este repositório contém o firmware em C de um inversor trifásico para o microcontrolador TI C2000 TMS320F28379D. O projeto usa o Code Composer Studio (CCS).

- `main.c` contém a inicialização do firmware e a rotina de interrupção do ADC (`isr_adc`), que calcula as referências das três fases e atualiza os comparadores dos módulos ePWM.
- `Peripheral_Setup.c` e `Peripheral_Setup.h` definem a configuração de GPIO, ePWM e ADC. O ePWM1 dispara as conversões do ADC.
- Os arquivos `F2837xD_*` dão suporte ao microcontrolador. A configuração de depuração do alvo fica em `targetConfigs/TMS320F28379D.ccxml`.

**Os agentes nunca devem alterar arquivos `F2837xD_*`, em nenhuma branch.**

## Fluxo de trabalho no Git

No início de **cada tarefa**, execute `git branch --show-current` e `git status --short` antes de editar. Use a branch ativa para confirmar o contexto da tarefa e preserve as alterações locais que já estiverem presentes. Confira a branch novamente antes de executar um merge.

**Até nova orientação, agentes nunca devem criar commits neste repositório.** Deixe as alterações na árvore de trabalho para revisão e commit pelo usuário.

| Branch | Finalidade |
| --- | --- |
| `dev-mf` | Desenvolvimento do código de controle em malha fechada. |
| `opt-ma` | Otimização do código de controle em malha aberta. |
| `master` | Recebe exclusivamente merges de `dev-mf` e `opt-ma` quando as funcionalidades estiverem concluídas. |

Se a branch ativa não corresponder à tarefa, ou se `git branch --show-current` retornar vazio (`HEAD` destacado), resolva o contexto da branch antes de editar. Consulte o usuário caso a branch de destino esteja ambígua. Conduza o desenvolvimento nas branches de trabalho.

## Código claro e de fácil leitura

Escreva código C que permita acompanhar o fluxo do firmware em ordem de execução.

- Use nomes que indiquem a função de cada variável, constante e função. Indique a unidade das grandezas quando necessário.
- Prefira condições e cálculos diretos. Divida expressões longas em etapas com nomes que expliquem o significado de cada resultado intermediário.
- Agrupe operações relacionadas e siga a formatação do código ao redor.
- Use comentários para explicar decisões que dependem do hardware ou da temporização, como a ordem de escrita em registradores.
