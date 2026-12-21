# SONIVEX MixAura AT 007 — Auditoria técnica
Data: 19/12/2026

## Escopo e integridade
- Projeto recebido: SONIVEX_MIXAURA_AT_007_GITHUB_READY_2026-12-19.zip
- Áudio recebido: Projeto_novo.wav
- Código-fonte inspecionado: TuneEngine.cpp/.h, PitchDetector.h, KeyDetector.h, PsolaShifter.h, Scales.h e CMakeLists.txt.
- Não foram alterados algoritmos, presets, IDs, licença ou interface nesta rodada. A inspeção não demonstrou um defeito isolado que justificasse uma alteração DSP sem risco de regressão.

## Build e testes executados
- CMake configure Linux x64, Release, MIXAURA_BUILD_PLUGIN=OFF: PASS.
- Build dos alvos do motor e testes: PASS.
- CTest: 3/3 PASS (robotic_regression, psola_boundary, dsp_stress_20000_blocks), 27,13 s.
- engine_tests: PASS, 0 falhas, 48,79 s.
- Testes reportados pelo executável: detecção F0 sintética, correção Natural/Hard Tune, vibrato, escala, Auto-Key, silêncio/ruído, 12 notas, 13 escalas x 3 tonalidades, transições, 35 presets, 20.000 combinações de parâmetros/escalas e 20.000 amostras de stress.
- Os 20.000 blocos/amostras/combinações são métricas de carga ou casos da suíte, não devem ser apresentados como 50.000 testes independentes.
- pluginval e FL Studio: NÃO EXECUTADOS nesta sessão.
- Windows x64 VST3 LIVE/HEAVY: NÃO COMPILADOS nesta sessão. O CMake foi configurado explicitamente sem o plugin.

## Métricas medidas pelo engine_tests
- Low Latency: 1.284 amostras = 26,8 ms a 48 kHz (latência informada pelo teste).
- High Quality: 1.924 amostras = 40,1 ms a 48 kHz.
- CPU estéreo: 5,12% de um núcleo (Low Latency); 16,70% de um núcleo (High Quality).
- São resultados do benchmark local da suíte, não medições dentro do FL Studio.

## Áudio Projeto_novo.wav
- 109,785 s; estéreo; 44.100 Hz.
- Pico observado: 0,5278 (aprox. -5,55 dBFS).
- RMS global: 0,02851 (aprox. -30,9 dBFS).
- Correlação L/R: 0,999995 (quase dual-mono).
- A análise encontrou conteúdo vocal detectável principalmente entre 90,5 s e 108,8 s; os primeiros ~90 s não apresentaram voz detectável pelo gate RMS usado.
- Estimativa tonal global preliminar por YIN + perfil Krumhansl: Ré menor (0,543) e Ré maior (0,533), com separação insuficiente.
- As frases finais também mostram evidência local de Sol maior/menor. Portanto a tonalidade/escala não está determinada com segurança e pode haver mudança de centro tonal, ambiguidade modal ou limitações do estimador.
- Nenhuma correção definitiva foi aplicada. Não foi criado `Projeto_novo_MIXAURA_FINAL.wav`, pois escolher D minor, D major ou G sem confirmação contrariaria a exigência de não forçar tonalidade.

## Limitações e próximos passos necessários
1. Confirmar a tonalidade musical (ou autorizar correção cromática sem escala fixa) antes de renderizar o WAV corrigido.
2. Executar Windows x64 com JUCE 8.0.4 para compilar LIVE/HEAVY, pluginval e testes no FL Studio.
3. Fazer A/B nivelado e auditivo com Waves Tune Real-Time e Antares; não há evidência nesta sessão para declarar equivalência ou superioridade.
4. Uma medição real de latência em host e avaliação auditiva humana ainda são necessárias.

## Conclusão
A compilação Linux do motor e a suíte offline disponível passaram. Isso não equivale a uma release VST3 Windows validada. Não foram feitas mudanças DSP sem comprovação, nem foi aplicada correção musical definitiva ao áudio ambíguo.
