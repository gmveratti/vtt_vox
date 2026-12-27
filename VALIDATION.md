# Revisão de DSP no PR 1

Teste local em Linux, GCC 14, com `g++ -std=c++20 -O3 -Wall -Wextra Tests.cpp -o verify && ./verify`. Os 30 cenários e as regressões em Tests.cpp passaram. A execução regenera provas no diretório de trabalho. As imagens, WAVs, CSVs e RESULTS.log já versionados documentam a revisão Windows anterior. Gere as novas provas em uma pasta separada antes de comparar.

- Width Solo em mono preservou a saída de referência amostra por amostra.
- Com Mix Listen ativo, blocos de 64 com drenagem da fila e 1024 sem drenagem produziram resultados idênticos e diferentes do controle sem correção.
- Os três perfis produziram sinais distintos. O modo serial alterou o sinal sem produzir valores não finitos. A análise sinalizou o pico persistente de teste em 3040 Hz.
- Full Lead a 50% no teste sintético deu 2,73 dB de redução Clean e 6,82 dB em Density. O resíduo mono de Width ficou em −171,88 dBFS.
- Nos WAVs de quatro segundos gerados por Proof.h, a diferença entre Harmonics e Density foi de −35,09 dB em relação a Density, antes −53,81 dB. Métrica de energia calculada por 10 log10(sum((H−D)²)/sum(D²)) sobre os dois canais PCM convertidos para ponto flutuante. Inclui o ajuste de nível. Não mede diretamente distorção ou qualidade perceptiva.

Esta revisão ainda exige build JUCE no Windows, smoke, pluginval, DAW e avaliação auditiva em gravações reais. Compare em especial aspereza, acúmulo nos graves, ganho nas primeiras sílabas e preservação de ataques.

# Histórico da primeira versão · Windows x64

Compilação Release com MSVC 19.44, SDK Windows 10.0.26100, CMake 4.4.4 e JUCE 8.0.6. A primeira configuração, compilação final e validação usam

```powershell
git clone https://github.com/gmveratti/vtt_vox.git .
git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE.git build/JUCE
cmake -S . -B out -A x64 "-DFETCHCONTENT_SOURCE_DIR_JUCE=$PWD/build/JUCE"
cmake --build out --config Release --parallel 3
ctest --test-dir out -C Release -j 2 --output-on-failure
```

O clone inicial continha apenas o prompt. Para reconstruir use a árvore de trabalho local com os arquivos gerados. A compilação local não instala o plugin no sistema.

## O que as medições cobrem

| Ensaio | Resultado |
|---|---|
| Clean v1, 48 kHz | 5,68909 / 9 / 3,31091 dB nas amostras 480, 48000 e 52800. Erro inferior a 0,0001 dB contra solução fechada nas 96 mil amostras. Ratio unitário após reset. Ver clean.csv |
| Matriz do motor | Mono e estéreo em 44,1, 48 e 96 kHz com blocos 1, 64, 257, 1024 e aleatórios. 30 combinações com extremos, valores finitos, impulso, silêncio e reset |
| Latência | Pico de impulso em 16 amostras, compensação declarada ao host. Nulidade exata com FOCUS 0 e trims neutros após alinhamento. Dry também testado |
| Seletividade | Rajada de 7 kHz sobre 500 Hz, limite de 6 dB. Variação de −6,00044 e −0,00735 dB respectivamente |
| Width | Erro RMS da soma (L+R)/2 contra o centro de −171,86 dBFS, com Width a 100%, sinal idêntico nos canais, sem compensação nem ambiência |
| Harmonics | Seno de 210 Hz, solo a 65%. H2 em −60,56 e H3 em −57,43 dBFS. No estímulo pré-saturado, variação RMS de −0,345 dB após reduzir o retorno com o nível de entrada |
| Aliasing | Excitação a 9500 Hz no ramo não linear, análise de uma dobra em 1 kHz. −56,22 dBFS a 2× e −162,46 dBFS a 4×. O teste cobre uma frequência, sem estimar a distorção total |
| Cauda | Com feedback 82%, delay 55 ms e plate de 0,5 s, o último segundo de seis fica abaixo de −120 dBFS RMS |
| LEARN | Silêncio ignorado, 80 janelas ativas, cancelamento, sinal insuficiente, aviso de clipping e incerteza sem pausas. Sugestão sem gravação automática |
| Host | Duas instâncias JUCE, serialização e restauração, nove combinações de buses, referência sem vazamento com entrada vocal em silêncio, mono → estéreo e snapshots do editor |

## Provas para reproduzir

A pasta proof contém sinais sintéticos de 4 segundos a 48 kHz, 16 bits. Os cinco arquivos base são dry, center, density, harmonics e full. Cada estágio adiciona uma camada ao anterior. Full também habilita ambiência e Width. Os sufixos -mono, -small e -noise indicam a soma normalizada, uma simulação mono com filtros em 300 Hz e 6 kHz e a mesma cama de ruído para todos os estágios. A cama de ruído é uma referência de teste. Uma comparação em arranjo instrumental real continua pendente.

Ajustei os níveis por RMS estéreo nas mesmas janelas ativas do estímulo, 390 ms de cada intervalo de 500 ms, compensando a latência e desligando Auto gain. O CSV proof/levels.csv registra o ganho aplicado e o RMS das rajadas de ruído filtrado que representam consoantes. A métrica é RMS em dBFS. Não foi feita medição BS.1770 nem comprovada diferença em LU.

## Escuta pendente

Não havia vozes ou instrumental autorizados no repositório. Os testes de sinais não estabelecem preferência musical, inteligibilidade, preservação perceptiva do vibrato ou ausência de artefatos em uso real. Pluginval não foi encontrado. O teste de integração instancia o processador JUCE e renderiza o editor diretamente. Faltam varredura por uma DAW, reprodução pelo dispositivo de áudio e avaliação de carga com múltiplas faixas.

1. Selecione quatro trechos autorizados de 15 a 30 s com pausas, finais de frase, ataques e vibrato. Inclua voz fina, grave, sibilante e já processada.
2. Em uma sessão com compensação de latência ativa, exporte as cinco versões do mesmo trecho. Use Full Lead 50%, desligue Auto gain e mute as camadas para isolar os estágios. Zere Space até o último estágio.
3. Meça a voz em janelas ativas idênticas com medidor compatível BS.1770. Ajuste o ganho pós-efeito para diferença de até 0,5 LU. Mantenha o mesmo instrumental sem reajustar seus faders.
4. Alterne a ordem sem revelar o preset. Compare solo e mix em estéreo, mono e caixa pequena. Anote corpo, proximidade, dicção, vibrato, aspereza, perda das consoantes, respirações, bombeamento, caudas e estabilidade do centro.
5. Repita com FOCUS 0/50/100%, Width sem modulação e Mix Listen ligado/desligado. Automatize presets e trims. Verifique reabertura da sessão, compensação de latência, CPU, falhas de áudio e efeitos de fechar o editor. Registre host, interface, buffer e trechos problemáticos.

## Ajustes após as primeiras provas

No sinal de quatro parciais a partir de 193 Hz, o primeiro Full Lead produziu 0,98 dB no Clean e 3,97 dB em Density. Com os thresholds em −26 e −31 dB, a média do último segundo a 50% chegou a 2,76 e 6,85 dB. O teste exige 2–4 e 6–10 dB para esse estímulo. O teste de congelamento inicialmente lia as 16 amostras finais ainda em trânsito. A verificação agora começa quando o silêncio alcança o detector alinhado.

Os cinco estágios deram −18,7884 dBFS RMS ativo antes de quantizar os WAV. A rajada filtrada passou de −27,59 para −27,28 dBFS RMS na versão completa. A comparação não substitui escuta de consoantes reais.

