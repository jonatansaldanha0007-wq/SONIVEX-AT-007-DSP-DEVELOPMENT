# SONIVEX MixAura AT-007 — Remocao de senha/licenca e auditoria conservadora (2026-12-20)

Backup: branch `backup-antes-remocao-licenca` (estado anterior intacto no GitHub).

## Arquivos removidos
- plugin/LicenseClient.cpp (WinHTTP para /api/license.json, license.dat, deviceId, Gmail/codigo)
- plugin/LicenseClient.h

## Arquivos modificados (somente linhas de licenca/senha)
- CMakeLists.txt: retirado LicenseClient.cpp das fontes e o link com `winhttp` (usado so pela licenca).
- plugin/PluginProcessor.h: retirado include, membro `licenseClient` e os 5 metodos de licenca.
- plugin/PluginProcessor.cpp: retirada a linha `if (!isLicensed()) { buffer.clear(); return; }` que silenciava o audio.
- plugin/PluginEditor.h: retirados campos Gmail/senha, botoes, status, thread/mutex de validacao e `setProcessingUiVisible`.
- plugin/PluginEditor.cpp: retirados setup/bounds dos campos, tela "ATIVACAO", validacao periodica em thread,
  ocultacao dos controles sem licenca. Nada mais foi tocado (DSP, layout, cores, animacoes, presets).

Verificacao: busca por licen|senha|password|gmail|winhttp no codigo-fonte = 0 ocorrencias.
O plugin agora abre com todos os controles visiveis e processa audio sem autenticacao.

## Testes (Linux x64, clang/zig c++ 0.17, -O2)
- EngineTests: 23/23 PASS (F0 E2..A5 pior erro 0.341 c; Auto-Key G maior correto, confirma em 2.54 s, sem trocas apos confirmacao,
  sinal seco ate confirmar; 12 notas; 13 escalas x 3 tons; sem cliques em Hard Tune; 45/45 presets; stress 20.000).
- PsolaBoundaryTests: PASS. stress_20000_blocks: 320.000 amostras, 0 invalidas. RoboticRegressionTests: 360 casos, 0 falhas.
- Plugin (PluginProcessor.cpp/PluginEditor.cpp): verificacao de sintaxe contra JUCE 8.0.4 sem erros no codigo do projeto
  (o unico erro vem do cabecalho do JUCE por falta das definicoes geradas pelo CMake, identico na versao de backup).

## Bugs encontrados / correcoes
- Nenhum bug de DSP, Auto-Key ou estabilidade foi comprovado pelos testes; nenhuma alteracao preventiva feita.

## Pendente (nao verificavel neste ambiente)
- Compilacao real do VST3 Windows x64 e teste no FL Studio (token GitHub sem escopo `workflow`; ver ci/vst3-windows.yml).
- Medicao de CPU/memoria em DAW, buffers do host e cenarios de acordes/modulacao alem dos testes existentes.
- Comparacao com Waves Tune / Antares.
