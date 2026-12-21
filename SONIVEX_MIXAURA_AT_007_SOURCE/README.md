# SONIVEX MIX AURA AT 007 — build experimental de refinamento

Esta pasta deriva exclusivamente do ZIP de continuação enviado em 17/12/2026.

- `engine/`: código-fonte C++ do motor e presets.
- `plugin/`: código-fonte JUCE do plugin.
- `tests/RoboticRegressionTests.cpp`: regressão focada nova.
- `demonstracoes_v2/`: 140 renders (35 presets × 2 vozes × LIVE/STUDIO), dois WAVs originais, CSV de métricas e comparação.
- `RELATORIO_REFINAMENTO_ROBOTICO_2026-12-17.md`: alterações, resultados e limitações.

**Importante:** esta entrega não contém VST3 Windows compilado. `libmixaura_refined.so` é somente biblioteca Linux de teste do motor DSP.

Para compilar e testar o motor DSP sem JUCE ou conexão com a internet:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIXAURA_BUILD_PLUGIN=OFF
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Para compilar o plugin JUCE VST3/Standalone, mantenha `MIXAURA_BUILD_PLUGIN=ON` (padrão) e disponibilize JUCE 8.0.4 localmente por `-DJUCE_DIR=/caminho/JUCE` ou permita o download pelo CMake.

A bateria extensa `EngineTests` pode ser habilitada com `-DMIXAURA_ENABLE_SLOW_TESTS=ON`; ela não faz parte do CTest rápido por levar vários minutos. Veja `RELATORIO_AUDITORIA_FINAL_2026-12-17.md` e `tests/RESULTADOS_CTEST_2026-12-17.txt` para os resultados e limitações desta revisão.

A escala usada nos renders é cromática, por falta de tonalidade confirmada. O A/B com Waves/Antares e a validação no Windows/FL Studio ainda exigem esses plugins e ambiente externo.

## GitHub Actions

O workflow `.github/workflows/ci.yml` executa duas tarefas independentes:

1. compila o motor DSP no Linux e roda os três testes rápidos do CTest;
2. configura JUCE 8.0.4 via FetchContent no Windows x64, compila o alvo VST3 e publica o bundle como artefato da execução.

Para iniciar a compilação, envie esta pasta para o repositório GitHub incluindo `.github/workflows/ci.yml` e abra **Actions**. O job `Windows x64 VST3 build` é o que gera o plugin para FL Studio. O job Linux valida apenas o motor DSP; ele não gera VST3.

A primeira compilação Windows depende do GitHub Actions conseguir baixar JUCE 8.0.4. Se o build falhar, consulte o primeiro erro do log antes de alterar o DSP.
