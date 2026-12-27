# VTT VOX
- [x] Leitura integral, main limpa, projeto exclusivo, sem AGENTS.md, sem material vocal.
- [x] CMake, Clean v1 e CSV
- [x] Centro, FOCUS, efeitos, latência
- [x] Camadas e proteção dinâmica
- [x] LEARN e Mix Listen
- [x] Integração, estado, presets e painel
- [x] Matriz DSP e comparações
- [x] Build, inspeção visual, documentação
- [ ] Escuta musical em DAW com gravações autorizadas

## Ciclos verificados

1. Clean passou contra curva fechada, CSV em quatro divisões de bloco.
2. Corrigidos conflito std::decay e erro de fechamento do teste. Matriz inicial passou.
3. Reduzida perda no sinal sintético saturado de 4,71 dB para 0,34 dB. Medida a diferença entre oversampling 2× e 4×.
4. Builds x64, estado, leitura do editor e nove roteamentos de buses aprovados. Removida leitura duplicada do FOCUS.
5. Ajustados thresholds, unidades e início do teste de silêncio alinhado. Em Release passaram 2/2 suítes, incluindo 30 casos do motor. Inspecionadas vistas padrão, mínima e seis módulos. pluginval indisponível. Ver VALIDATION.md.
