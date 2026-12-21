# SONIVEX MIX AURA AT 007 — Auditoria e correções incrementais

Data: 17/12/2026  
Base: pacote `SONIVEX_MIXAURA_AT_007_CORRECAO_PSOLA_2026-12-17.zip` e fontes extraídas desta conversa.

## Correções aplicadas nesta rodada

1. **Centro tonal no modo Natural:** reduzido de 10 Hz para 3 Hz. O teste completo havia mostrado erro médio de 29,353 cents no centro do vibrato e uma troca indevida de tonalidade após a confirmação do Auto-Key. Com 3 Hz, os mesmos testes passaram: erro de centro de 0,400 cents e zero trocas após confirmação. Hard Tune permanece em 18 Hz.
2. **CMake desacoplado do JUCE para testes DSP:** adicionado `MIXAURA_BUILD_PLUGIN` (padrão `ON`). Com `-DMIXAURA_BUILD_PLUGIN=OFF`, o motor e os testes compilam sem baixar JUCE. O plugin VST3/Standalone continua no caminho padrão quando a opção está ligada.
3. **Regressão PSOLA automatizada:** adicionado `tests/PsolaBoundaryTests.cpp`, com latência válida (`2 * maxPeriod + 4`), mudanças de frequência e razão de síntese, verificação de amostras finitas, RMS e degrau máximo.
4. **Bateria de testes:** adicionada `RoboticRegressionTests` e os testes rápidos ao CTest. A geração de voz de teste foi otimizada (cálculo equivalente da envoltória e sessão longa sintética simples) para reduzir custo sem alterar o DSP do plugin.

## Testes executados nesta rodada

Comando de configuração:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIXAURA_BUILD_PLUGIN=OFF
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Resultado do CTest: **3/3 aprovados**.

- `robotic_regression`: 35 presets × 4 sample rates × 2 qualidades = 280 casos; 1.000 trocas LIVE/STUDIO; 0 falhas.
- `psola_boundary`: 142.076 amostras finitas; RMS 0,150163; degrau máximo entre amostras 0,070063; dentro dos limites do teste.
- `dsp_stress_20000_blocks`: 20.000 blocos / 320.000 amostras; 0 NaN/Inf; pico absoluto 0,234977.

O teste PSOLA foi corrigido para respeitar a latência mínima exigida pelo próprio shifter. Com essa latência válida, o degrau máximo medido foi 0,070063 tanto na versão com crossfade de cobertura quanto na versão anterior com fallback por limiar. Portanto, **não há evidência comparativa de redução de clicks nessa métrica**; o teste demonstra apenas que a versão atual permanece finita e dentro do limite estabelecido.

## Bateria extensa `EngineTests`

A bateria extensa foi recompilada e executada, mas não terminou dentro do limite de 170 segundos desta sessão. Os testes iniciais de detecção F0, correção Natural/Hard, vibrato, escalas, Auto-Key, ruído, 12 notas, 13 escalas, slide, troca de notas e sessão longa passaram na última execução observada. Foram processados 24 dos 35 presets antes do timeout, sem falha nos resultados impressos. Como a execução não chegou ao fim, **a suíte completa não é declarada aprovada**.

Para executar a bateria extensa manualmente, configure com `-DMIXAURA_ENABLE_SLOW_TESTS=ON` e rode `ctest -L slow --output-on-failure`, ou execute `build/engine_tests` diretamente.

## Itens ainda não verificáveis neste ambiente

1. **Sincronização glotal do PSOLA:** ainda não implementada. O motor continua usando marcas de período estimadas. A mudança exige detector de pitch marks robusto e testes em voz real, especialmente para consoantes, notas agudas, soprosas e transientes. Não foi introduzida uma heurística de pico sem evidência suficiente.
2. **A/B auditivo com Antares Auto-Tune e Waves Tune Real-Time:** não executado porque os plugins comerciais não estão instalados/licenciados neste ambiente. Documentação pública não substitui comparação de áudio renderizado.
3. **VST3 Windows / FL Studio:** não compilado nem validado. O ambiente é Linux x86_64, sem JUCE local, sem compilador Windows, sem Wine e sem FL Studio. A tentativa de configurar o build padrão falhou ao tentar baixar JUCE 8.0.4, pois o ambiente não conseguiu resolver `github.com` (DNS/rede).
4. **Aprovação auditiva final:** os testes numéricos não substituem escuta humana dos renders e uso real no FL Studio com interface/driver de áudio.

## Integridade e preservação

- Os 35 presets mantêm nomes e ordem; nenhuma alteração de nomes foi feita nesta rodada.
- Não foram adicionados efeitos, saturação ou processamento não solicitado.
- Os testes novos e o modo offline alteram a infraestrutura de compilação/teste, não a interface do usuário.

## Conclusão

Foram corrigidos dois problemas objetivos encontrados na verificação (resposta do centro tonal no modo Natural e dependência obrigatória de JUCE para testes DSP) e adicionada uma regressão PSOLA automatizada. Os três testes rápidos passam. **Não é tecnicamente correto declarar o produto sem pendências** enquanto faltarem sincronização glotal validada, A/B com os plugins de referência e build/ensaio no Windows com FL Studio.
