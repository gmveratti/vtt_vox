# VTT VOX · VTT Audio

Efeito vocal local em C++20. Windows x64, VST3 e Standalone. O VST3 usa fabricante Vtta, produto Vvox e categoria Fx/Dynamics. O processamento funciona offline. O projeto não inclui correção de afinação, alteração de formantes, modelos de IA ou referência tonal.

## Gerar novamente

Use Visual Studio 2022 Build Tools com C++ x64 e SDK Windows, Git e CMake 3.22 ou posterior. Na raiz, em PowerShell, execute

```powershell
cmake -S . -B out -A x64
cmake --build out --config Release --parallel 3
ctest --test-dir out -C Release --output-on-failure
```

O CMake obtém JUCE 8.0.6 na primeira configuração. Para repetir o build local com o checkout já baixado, acrescente `"-DFETCHCONTENT_SOURCE_DIR_JUCE=$PWD/build/JUCE"` à configuração. O checkout usado é 51a8a6d7aeae7326956d747737ccf1575e61e209. Consulte a [licença do JUCE](https://github.com/juce-framework/JUCE/blob/8.0.6/LICENSE.md) e os avisos das dependências antes de distribuir. Estes artefatos são para validação local. Não há instalação automática.

- Pacote VST3 em `out/Vox_artefacts/Release/VST3/VTT VOX.vst3`. Mantenha a pasta inteira. Use um host que permita varrer esse diretório de desenvolvimento.
- Executável em `out/Vox_artefacts/Release/Standalone/VTT VOX.exe`. Selecione o dispositivo no menu de áudio e monitore com fones para evitar realimentação.
- Testes isolados sem JUCE com `cmake -S . -B build/core -A x64 -DENGINE_ONLY=ON`, `cmake --build build/core --config Release` e `ctest --test-dir build/core -C Release`.
- O CTest grava os resultados no diretório de build. Rode `out/Release/verify.exe` e `out/Release/smoke.exe` a partir da raiz para atualizar diretamente o CSV, as provas e as imagens locais.

## Primeira sessão

1. Insira o efeito antes do processamento da mix. Ajuste Input evitando picos a 0 dBFS. O processador não tem limitador final.
2. Comece com Full Lead em 50%. Ouça o centro, acompanhe CLEAN GR e DE-ESS. Arraste os controles ou clique no valor para digitar. Duplo clique no botão rotativo repõe o padrão de fábrica do parâmetro. A seleção de preset substitui os ajustes. A/B alterna dois estados editáveis, com Natural inicialmente no B.
3. Use Dry para alternar com a entrada alinhada. Auto gain acompanha a energia média ativa antes do trim de saída e congela nas pausas. Espere estabilizar. Deixe Input e Output em 0 dB para a anulação em FOCUS 0%. O Mix fica em Detail → Plate & mix.
4. Ajuste Body, Presence e Air como correções em dB sobre a curva do macro. Ratio e High pass são os valores de referência a 50%. Em Natural, 50% usa 75 Hz, presença +1,5 dB, ar +1 dB, 2:1, 20/100 ms, knee 6 dB e limite de sibilância 3 dB. A 100% são +3, +2, 4:1 e 6 dB antes das proteções dinâmicas. FOCUS não escreve nos outros parâmetros.
5. Para manter a voz seca e central, zere Width e Space. Em Layers use D, H e W para silenciar ou isolar Density, Harmonics e Width. Motion desliga a modulação. O solo de Width é lateral e desaparece em mono. Em Delay, Beats é a fração de uma semínima. Sem BPM válido vale Delay em ms.
6. Ative LEARN durante uma interpretação com pausas. Oito segundos úteis em janelas de 100 ms geram uma proposta. Apply altera threshold, Body, Presence e Air. Undo restaura esses quatro valores enquanto o editor permanece aberto. Cancel ou 40 s sem completar a coleta preservam a regulagem. O diagnóstico é heurístico e pode confundir ruído tonal com voz.
7. No host, roteie o instrumental para o bus auxiliar Instrumental. Observe até duas regiões candidatas e alterne Mix Listen em Detail para ouvir ou retirar a sugestão na voz. O áudio auxiliar nunca entra na soma. A análise não altera o instrumental.

## Presets

| Estilo | Ajustes de partida |
|---|---|
| Full Lead | Nivelador, Density 50%, Harmonics 32%, Width 22%, Space 18% |
| Natural | Sem nivelador nem camadas, drive 1 dB e Space 8% |
| Rock Lead | Ataque 12 ms, Density 75%, drive 8 dB, Harmonics 60% |
| Pop | Air +1 dB, Sibilance 130%, Width 33% |
| Rap | Centro estreito, release 65 ms, Density 68%, Space 6% |
| Podcast | Passa-altas 90 Hz, Body +1 dB, Width e Space zerados |
| Backing | Corte 125 Hz, Presence −1 dB, Width 72% e Space 43% |

## Integração

O motor em Engine.h independe do host. Controls.h define os IDs estáveis e presets. Plugin.cpp mantém parâmetros, bancos A/B e estado XML versão 1. O callback opera sobre buffers já alocados, usa dados atômicos e passa estatísticas por uma fila de capacidade fixa. Analysis.h calcula medianas e sugestões em uma thread por instância. Editor.h consome a telemetria a 30 Hz.

Em Clean.h, use `vtt::clean_v1::Compressor`. Chame `prepare(sampleRate, maxBlock, channels)` antes do áudio, `reset()` para zerar a redução e `process(float* const* audio, int numSamples, const Params& params)` para processar canais planares in-place. Params recebe thresholdDb, ratio ≥ 1, kneeDb ≥ 0, attackMs e releaseMs positivos. A detecção é pelo maior pico absoluto entre canais. A envoltória suaviza a redução em dB. O método reduction() informa a redução positiva. Makeup, mix, automação e suavização de parâmetros pertencem ao wrapper. O núcleo não introduz latência.

Consulte [VALIDATION.md](VALIDATION.md) para medições, limitações e roteiro de escuta.

## Revisão de timbre e dinâmica

- Em Detail → Layers, use **Velvet** para maior assimetria, **Edge** para mais drive simétrico ou **Bloom** para drive variável que recua nos ataques. O seletor atua na camada Harmonics. Comece em 32% e compare com H mute em volume igualado. O novo retorno é mais forte e altera também sessões anteriores.
- Em Detail → Dynamics, **FET + Opto** troca o Clean por dois estágios vinculados em estéreo. O primeiro controla picos e o segundo nivela com memória. Threshold e Makeup permanecem ativos. Ratio, Attack, Release e Knee pertencem ao Clean. O modo serial usa tempos próprios e vem desligado. São aproximações comportamentais.
- O visor de entrada acompanha 15 bandas de 95 Hz a 12,16 kHz. LEARN verifica picos persistentes na faixa de presença e limita a atenuação extra sugerida a 1 dB. Confira a sugestão antes de aplicar, pois uma nota sustentada pode parecer uma ressonância.
- Com saída mono, Width e seus controles ficam inativos. Mix Listen calcula as duas regiões diretamente no motor a cada 100 ms. Apenas as sugestões de LEARN usam a fila em segundo plano.
