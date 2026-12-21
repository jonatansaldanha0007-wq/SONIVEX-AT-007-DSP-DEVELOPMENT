# Validacao 2026-12-20 — branch v007-olho-anatomico-controles

- Presets: 35 originais preservados + 10 "Estilos BR" = 45 (Presets.h real tinha 35, nao 48; 2 em Hard Tune).
- RoboticRegressionTests: Presets=45; casos DSP=360; trocas LIVE/STUDIO=1000; falhas=0.
- PsolaBoundaryTests: PASS.
- EngineTests: TODOS OS TESTES PASSARAM (0 falhas). Erro residual: PH (Natural) 9.57 c; MC Jacare 3.99 c.
- Ambiente: Linux x64, clang (zig c++ 0.17), -O2, motor sem JUCE.
- Motor DSP: nao alterado nesta versao; nenhuma comparacao com Waves/Antares foi executada.
- Interface JUCE: palpebras anatomicas (pele escamosa deslizante, sem escala da iris), knobs metalicos. NAO compilada (sem build Windows ate o workflow rodar).
- Workflow: bloqueado (token sem escopo workflow, HTTP 404); copia em ci/vst3-windows.yml.
