# Relatório PSOLA — correção de cobertura e revalidação

Base: pacote de refinamento do SONIVEX MIX AURA AT 007.

## Alteração mantida

Arquivo: `engine/PsolaShifter.h`.

A saída normaliza o overlap-add quando existe cobertura e faz uma transição contínua para o áudio seco atrasado quando a cobertura desaparece, em vez de alternar por um limiar rígido.

## Revalidação corrigida

Foi adicionado `tests/PsolaBoundaryTests.cpp`, agora usando a latência mínima coerente com o contrato do shifter: `2 * maxPeriod + 4` (1.924 amostras para maxPeriod=960 a 48 kHz).

Resultado atual: PASS; 142.076 amostras finitas; RMS 0,150163; degrau máximo 0,070063.

**Correção de interpretação:** a primeira medição exploratória desta alteração usou latência de 1.028 amostras, inferior à latência mínima requerida para `maxPeriod=960`. Aquela comparação não deve ser usada como evidência de melhora. Repetindo com latência válida, a versão anterior e a atual produziram o mesmo degrau máximo de 0,070063. Portanto, a implementação atual passa o teste de limite, mas não foi demonstrado que reduz clicks em comparação à versão anterior.

## Limitação do algoritmo

O PSOLA ainda usa marcas de período estimadas, não marcas glotais detectadas por um pitch-mark tracker robusto. Essa etapa continua por implementar e validar em vozes reais. Não foi adicionada uma heurística de pico sem validação auditiva e quantitativa suficiente.

Ver `RELATORIO_AUDITORIA_FINAL_2026-12-17.md` para o estado completo do projeto, inclusive testes, build e limitações de host.
