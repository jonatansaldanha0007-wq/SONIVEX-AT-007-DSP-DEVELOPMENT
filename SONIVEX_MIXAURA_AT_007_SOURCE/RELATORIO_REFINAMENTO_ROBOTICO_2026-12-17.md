# SONIVEX MIX AURA AT 007 — Refinamento Robótico Experimental
Data: 17/12/2026

## Base e escopo
- Base de origem: ZIP `SONIVEX_MIXAURA_AT_007_CONTINUACAO_REFINAMENTO_2026-12-17.zip` enviado pelo usuário.
- Nenhum outro projeto foi usado como base.
- O ZIP de origem continha 35 presets. Os 35 nomes e a ordem foram preservados; os valores foram alterados nesta revisão por solicitação explícita de tornar a correção audível em todos os presets.
- SHA-256 anterior de `engine/Presets.h`: `cf54c0f757a7f6239b96d2d1f2a9acaf91020970de1f19bd6e833905bb2f3f0f`.
- SHA-256 novo de `engine/Presets.h`: `fd07359193a20a885793d3e50ece10c6ed4d36c79feaf879ad9acb704781475c`.

## Alterações aplicadas
1. Biblioteca de presets: todos os 35 presets agora usam Amount 100%; Retune entre 0 e 8 ms; Flex Tune entre 0 e 12%; Humanize entre 0 e 5%. Nomes e ordem preservados.
2. Os presets pesados e hard usam velocidades de correção de 0–0,5 ms e removem Flex/Humanize/vibrato para produzir quantização muito mais evidente.
3. Nesta revisão inicial, o centro tonal foi acelerado para 10 Hz no modo Natural e 18 Hz no Hard Tune. A auditoria posterior detectou que 10 Hz seguia parte do vibrato e causava instabilidade nos testes; a correção mais recente restaurou 3 Hz no modo Natural e manteve 18 Hz no Hard Tune.
4. Limite inferior de suavização do retune reduzido de 0,7 ms para 0,1 ms.
5. Reset de buffers do PSOLA e do buffer de análise convertido para reset lógico por geração. A troca LIVE/STUDIO deixa de limpar vetores grandes com `std::fill` em operação normal; a preparação/alocação continua em `prepare()`.
6. Criado `tests/RoboticRegressionTests.cpp` para verificar os 35 presets, processamento mono/estéreo, quatro taxas de amostragem, dois modos de qualidade, saída finita e 1.000 trocas LIVE/STUDIO.

## Resultados executados
- Compilação C++17 do motor DSP: PASS.
- Regressão focada: 280 combinações (35 presets × 4 sample rates × 2 modos LIVE/STUDIO): 0 falhas.
- Trocas LIVE/STUDIO repetidas: 1.000; saída finita: PASS.
- Taxas testadas: 44,1 / 48 / 88,2 / 96 kHz.
- 140 renders reais de áudio: 35 presets × 2 vozes × LIVE/STUDIO.
- 2 originais incluídos; total de WAVs: 142.
- Todos os WAVs verificados: 0 NaN, 0 Inf; pico absoluto máximo observado: 0,5409 (abaixo de full scale).
- Métrica auxiliar independente YIN em 30 pares de comparação (seleção de presets/vozes/modos): mediana agregada da distância ao semitom cromático mais próximo caiu de 12,15 para 8,29 cents (redução de 31,8%). Isso é evidência de maior quantização/afinação no conjunto selecionado, não mede timbre, fase, consoantes, formantes ou aprovação auditiva.

## Limitações importantes
- Não foi executado A/B real com Waves Tune ou Antares Auto-Tune: esses plugins comerciais não estão instalados/disponíveis neste ambiente. Foram consultados seus manuais e guias oficiais para orientar parâmetros.
- Não foi possível compilar o VST3 nem executar pluginval ou abrir o FL Studio neste ambiente. A biblioteca `.so` incluída é apenas um artefato Linux de teste do motor, não um VST3 Windows.
- A suíte antiga `EngineTests.cpp` não terminou dentro do limite de execução de 5 minutos nesta sessão; por isso, não é declarada como aprovada nesta revisão. A nova regressão focada terminou com 0 falhas.
- A sincronização fina dos pontos PSOLA com pulsos glotais ainda não foi implementada. É uma investigação pendente relevante para reduzir os artefatos de tecido rasgado/metalização.
- Os WAVs foram processados com escala cromática, pois não foi fornecida tonalidade/escala confirmada. Para uma música específica, deve-se configurar a tonalidade correta.
- Não há aprovação auditiva humana. O usuário ainda precisa avaliar os WAVs.

## Referências oficiais consultadas
- Antares Auto-Tune FAQ: Retune Speed 0 ms para efeito hard-tuned; Humanize e Flex Tune alteram o comportamento da correção.
  https://help.antarestech.com/hc/en-us/articles/42855736822932-AutoTune-FAQ
- Antares Auto-Tune Best Practices: 0–5 ms para correção instantânea/efeito clássico; Flex Tune 0 puxa todas as notas à escala.
  https://help.antarestech.com/hc/en-us/articles/42858099043092-AutoTune-Best-Practices
- Waves Tune Real-Time User Guide: Speed rápido achata o contorno de pitch; Note Transition rápido pode soar jumpy/quantized; Tolerance controla quando a transição começa.
  https://assets.wavescdn.com/pdf/plugins/tune-real-time.pdf

## Avaliação necessária
Ouvir principalmente `Auto-Tune Pesado`, `Auto-Tune Trap Pesado` e `Mix Aura Autotune 100%`. Aumentar a correção não garante naturalidade; os eventuais estalos e cortes devem ser confirmados auditivamente no host e na voz real.


## Aditivo de auditoria — 17/12/2026

A configuração Natural foi ajustada de 10 Hz para 3 Hz após a bateria de testes identificar erro de centro de vibrato (29,353 cents) e uma troca de tonalidade após a confirmação do Auto-Key. Com 3 Hz, os testes correspondentes passaram: 0,400 cents de erro de centro e zero trocas após confirmação. Consulte `RELATORIO_AUDITORIA_FINAL_2026-12-17.md` para os resultados atualizados e pendências externas.
