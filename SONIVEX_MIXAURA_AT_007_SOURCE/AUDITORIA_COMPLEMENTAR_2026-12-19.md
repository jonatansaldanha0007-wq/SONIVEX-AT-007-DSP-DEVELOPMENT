# Auditoria complementar — SONIVEX MixAura AT 007

Data: 19/12/2026

## Identificação dos pacotes

Os dois ZIPs enviados nesta conversa são binariamente idênticos: ambos têm 161.136.928 bytes e SHA-256 `4f7f3e2bb48e5c88c6f75f7c4d82904962d2f8f566010568fc72d90ed10c396c`. Não há diferença técnica entre eles.

## Verificações executadas nesta sessão

- CMake configure Linux x64, Release, `MIXAURA_BUILD_PLUGIN=OFF`: aprovado.
- Build do motor e dos executáveis de teste: aprovado.
- CTest rápido: 3/3 aprovados (`robotic_regression`, `psola_boundary`, `dsp_stress_20000_blocks`). Tempo observado: 30,92 s.
- Suíte extensa `exhaustive_engine_tests`: iniciou, mas não terminou no limite de execução disponível nesta sessão. Não declarar aprovada.

## Melhorias de integração adicionadas

- Workflow GitHub Actions para testes DSP Linux.
- Workflow GitHub Actions para compilar o alvo VST3 Windows x64 com JUCE 8.0.4 e publicar o bundle como artefato.
- `.gitignore` para impedir envio de diretórios de build e arquivos temporários.
- README atualizado com instruções do pipeline e identificação do job que gera o VST3.

## Limitações que permanecem

- O ambiente desta auditoria não é Windows e não possui FL Studio; portanto, o VST3 Windows ainda precisa ser compilado no GitHub Actions e validado no FL Studio.
- A suíte extensa não terminou nesta sessão.
- Sincronização glotal/pitch marks robustos continua pendente no motor; não foi implementada heurística sem validação em voz real.
- A/B nivelado com Antares Auto-Tune e Waves Tune Real-Time não foi executado.
- Latência/CPU reais em host e aprovação auditiva humana continuam pendentes.
- Não alterei agressivamente o DSP, presets, nomes, IDs VST3, parâmetros ou layout nesta rodada, para evitar regressões sem referência auditiva e sem teste Windows.

## Próxima validação obrigatória

1. Enviar a pasta do projeto para o GitHub preservando `.github/workflows/ci.yml`.
2. Executar Actions e confirmar o job `Windows x64 VST3 build` como verde.
3. Baixar o artefato `SONIVEX-MixAura-AT-007-Windows-x64-VST3`.
4. Instalar no FL Studio e testar áudio, presets, Auto-Key, bypass, automação, salvar/abrir projeto e múltiplas instâncias.
5. Só então aprovar o pacote como release de usuário final.
