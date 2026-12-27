# VTT VOX | Astra médio

Construa o VTT VOX, processador vocal em tempo real da VTT Audio. Trabalhe na raiz de gmveratti/vtt_vox, código Vvox. Quero inserir o plugin numa faixa de voz seca, escolher um estilo, girar um controle e ouvir uma voz mais estável, clara e presente. Use a facilidade do Lift como referência de uso e crie design e algoritmos próprios.

## 1. Primeiro entregue uma cadeia audível

Implemente entrada com trim e medidor → passa-altas → EQ de corpo, presença e ar → compressor Clean v1 → de-esser → saturação suave → envios paralelos de delay e reverb → mix global e saída. Ofereça bypass por módulo, solo do detector do de-esser e comparação global com volume compensado. Preserve o centro da voz e a compatibilidade mono.

- No EQ use filtros estáveis e frequências limitadas pelo sample rate. Dê acesso a corte, ganho e frequência das bandas.
- No compressor exponha threshold, ratio, ataque, release, knee, makeup e redução real. Use o contrato ao fim deste prompt.
- No de-esser detecte sibilância em banda ajustável entre 4 e 10 kHz e atenue seletivamente os agudos, com limite de redução. Teste uma rajada a 7 kHz sobre tom a 500 Hz e meça a atenuação de ambos.
- Na saturação use curva suave com ganho compensado e oversampling 2× ou superior. Meça a latência, alinhe caminhos secos e processados e informe-a ao host. No delay forneça tempo em ms, sincronização opcional ao BPM, fallback sem transporte e feedback limitado. No reverb inclua pre-delay, duração e filtro de graves. Aplique ducking nos retornos enquanto o vocal estiver presente.

## 2. Faça o botão principal funcionar musicalmente

Chame o macro de FOCUS. Comece com estes pontos de calibração para o preset Natural. Com 0%, devolva o sinal seco alinhado, com trims neutros. A 50%, use HPF em 75 Hz, presença +1,5 dB, ar +1 dB, ratio 2:1, ataque 20 ms, release 100 ms, knee 6 dB e de-esser limitado a 3 dB. A 100%, mire presença +3 dB, ar +2 dB, ratio 4:1 e de-esser limitado a 6 dB. Interpole suavemente. Não aumente todos os efeitos na mesma proporção. Mantenha ambiência independente do grau de compressão e silenciosa em 0%. Evite duplicar o sinal seco. Preserve ajustes finos como offsets ao girar FOCUS, sem reescrever outros parâmetros automatizados.

Adicione LEARN acionado pelo usuário. Colete 8 segundos de voz ativa, mostre progresso, permita cancelar e ignore silêncio. Calcule nível típico, picos e energia relativa de graves e agudos. Use esses dados para sugerir threshold e pequenos ajustes tonais limitados a ±3 dB. Mostre o que mudou e ofereça Aplicar e Desfazer. Sem sinal suficiente, preserve o estado anterior. Faça os cálculos pesados em segundo plano. A compensação de volume deve comparar energia média de entrada e saída em trechos ativos, ser lenta, limitada a ±6 dB e congelar no silêncio. Permita desligá-la.

## 3. Interface e validação

Crie um painel de estúdio com metal grafite texturizado, cobre escovado, marcações marfim, iluminação discreta, sombras coerentes e um único símbolo V. Evite aspecto de desenho animado. Na vista principal, coloque presets e A/B no topo, FOCUS grande ao centro, entrada e saída nas laterais, redução de ganho visível e controles Body, Presence, Air, Sibilance e Space abaixo. Na vista detalhada permita editar cada módulo sem perder o contexto. Redimensionável, com entrada numérica e reset por duplo clique.

Entregue presets Natural, Rock Lead, Pop, Rap, Podcast e Backing com diferenças reais e documentadas. Teste anulação em FOCUS 0% com sinal seco alinhado, transições de presets, silêncio em LEARN, ausência de crescimento do feedback e alinhamento de latência. Se houver gravações autorizadas, compare trechos secos e processados com nível equivalente. Não alegue qualidade perceptiva com base apenas em testes sintéticos. Deixe correspondência tonal por referência e modelos de IA para uma etapa futura.

## 4. Prioridade sonora obrigatória | Fazer a voz ocupar a mix

O principal teste de produto é transformar uma interpretação fraca, fina ou distante em uma voz sólida e próxima, reconhecível mesmo em mono e em alto-falante pequeno. Preserve o vibrato, a dicção e a altura da voz principal. Não implemente autotune, correção por escala ou mudança de formantes. A cadeia básica anterior é a primeira entrega interna. Continue até integrar as etapas abaixo. Os valores são hipóteses de calibração a testar.

### Caminho central

1. Após o passa-altas, adicione nivelador lento antes do compressor. Estime nível em fala ou canto ativo com janela de 300–600 ms. Limite a correção inicial a ±4 dB, com transições suaves. Congele reforços em respirações, ruído ou silêncio. Não use gate abrupto. Depois use Clean para picos e mantenha o de-esser antes de alimentar as camadas. Evite somar makeup automático em vários módulos.
2. Amplie LEARN com estatísticas robustas de energia por banda e relação entre pico e nível médio. Meça a voz antes dos efeitos. Diferencie pouca energia nos médios-graves, excesso de médios abafados, aspereza e sibilância. Compare janelas ativas e pausas. Na ausência de pausas, marque ruído como incerto. Não force toda voz a uma curva universal. Se houver pouco sinal útil, clipping frequente ou ruído forte, mostre o problema e reduza a agressividade da proposta.
3. Em Body, localize energia útil aproximadamente entre 120 e 450 Hz, sem impor esse intervalo à fundamental. Use bell largo adaptativo limitado a +2 dB e contenção dinâmica de acúmulo em 200–500 Hz. Em Presence, proteja 2–5 kHz contra dureza. Vincule Air à sibilância residual. Uma gravação já brilhante deve receber menos excitação.

### Três retornos independentes, todos com mute e solo

- **Density** dá sustentação às sílabas. Envie uma cópia pós-de-esser para compressão paralela 6:1, ataque inicial 8 ms, release 90 ms e redução de 6–10 dB em trechos fortes. Filtre o detector para plosivas. Retorno inicial −16 dB relativo ao centro após compensação da cópia. Atenue em pausas. Corrija latência, confira polaridade e evite ganho duplicado na soma.
- **Harmonics** cria componentes novos que ajudam a perceber a voz em caixas pequenas. Use região grave/média com energia real como excitação. Teste curva assimétrica suave gerando H2 e H3. Extraia o resíduo não linear subtraindo a versão linear com ganho e fase equivalentes antes da decimação. Remova DC, limite agudos ásperos e preserve transientes reduzindo drive em consoantes. Compare aliasing em 2× e 4×. Meça ganho incremental em voz já saturada. Não prometa recuperar uma fundamental ausente.
- **Width** adiciona dimensão somente às cópias laterais. Mantenha o centro intacto. Comece com duas cópias filtradas acima de 250 Hz, atrasos distintos de 13 e 21 ms, modulação lenta descorrelacionada e baixa profundidade. Disponibilize opção sem modulação. Para compatibilidade mono, experimente S = (cópia A − cópia B)/2 e L = centro + S, R = centro − S. Limite a energia lateral e reduza-a se a correlação cair persistentemente. Em saída mono desative Width. Não cancele o corpo da voz ao somar os canais. Suporte mono para estéreo quando o host permitir.

Alimente Space com o centro. Use primeiras reflexões discretas, plate curta com pre-delay inicial de 35 ms e delay filtrado. Abaixe os retornos durante palavras e solte-os nas pausas. Evite realimentação entre camadas. Aplique a compensação global de volume uma única vez após a soma e antes do trim final.

### Preset principal Full Lead e comparação

Crie Full Lead além dos seis presets originais e use-o na primeira abertura. Na vista simples mantenha FOCUS central e dê acesso imediato a Body, Density, Presence, Width e Space. Na detalhada exponha as camadas e os controles anteriores. Em FOCUS 0%, todos os retornos e a compensação devem desaparecer. Em 50%, busque 2–4 dB de redução na via principal, sustentação paralela discreta e harmônicos contidos. Em 100%, intensifique Density e Harmonics sob limites de sibilância e ruído. Preserve a opção de voz íntima, seca e central mesmo com FOCUS alto. Width e Space não devem crescer obrigatoriamente com FOCUS.

Inclua Mix Listen opcional via sidechain do instrumental. Compare energia vocal e instrumental simultânea em bandas largas, em janelas com voz ativa. Mostre no máximo duas regiões prováveis de mascaramento. Permita ouvir sugestões de EQ na voz limitadas a ±1,5 dB e desfazer. O instrumental é apenas referência, nunca misture seu áudio na saída. Sem sidechain, mantenha o processamento vocal completo e indique que o contexto da mix está indisponível. Não alegue abrir espaço diretamente na faixa instrumental.

### Prova de resultado

- Exporte comparações de seco, centro, centro + Density, adição de Harmonics e versão completa. Iguale loudness nos mesmos trechos ativos, buscando diferença ≤0,5 LU com medidor compatível BS.1770. Se só houver RMS, identifique a métrica. Compare dentro da mesma mix com voz no mesmo nível. Confira mono, estéreo e simulação de caixa pequena. Inclua uma voz fina, uma grave, uma sibilante e outra já processada quando disponíveis. Sem vozes autorizadas, entregue roteiro de escuta e marque avaliação musical pendente.
- Verifique com estímulos próprios H2/H3, ruído nas pausas, preservação de consoantes, ganho em silêncio, ausência de vazamento do sidechain e soma mono do Width. Isole Width antes da compensação global e meça o erro da soma mono normalizada contra o centro, meta abaixo de −90 dBFS. Registre falhas. Testes sintéticos validam funcionamento, sem determinar preferência musical.

### Referências comentadas

- [Softube Harmonics](https://cdn.softube.com/uk/user-manuals/harmonics-analog-saturation-processor) e [iZotope sobre saturação vocal](https://www.izotope.com/community/blog/tube-saturation) para comparar densidade harmônica e preservação de dinâmica.
- [Soundtoys MicroShift](https://www.soundtoys.com/wp-content/uploads/MicroShift-Manual.pdf) para largura seletiva nas cópias. [iZotope Nectar](https://izotope.com/community/blog/how-to-mix-vocals-and-a-beat-with-unmask-in-nectar-3) para diagnóstico de competição entre voz e arranjo. As topologias e números propostos são próprios da VTT.

## Como executar e validar

Trabalhe como engenheiro de áudio e desenvolvedor de produto. Implemente, compile, teste e corrija em ciclos até entregar uma versão utilizável. Não pare na proposta, no layout ou no primeiro build. Leia AGENTS.md, confira o estado do Git e as convenções locais. Preserve alterações existentes. Use uma área de trabalho isolada para este produto. Em monorepo, mantenha as alterações dentro do diretório indicado, com CMake próprio configurável diretamente. Em repositório exclusivo, use a raiz. Não edite o VTTRIG, o outro plugin ou arquivos compartilhados fora do escopo. Não publique, faça merge ou instale no sistema.

Priorize Windows x64, VST3 e Standalone. Em projeto novo, use C++20, CMake e JUCE com versão fixa, respeitando licenças. Reaproveite a infraestrutura compatível existente. Separe o motor C++ da interface e do host. Dê ao plugin identificadores próprios, fabricante VTT Audio, código Vtta. Garanta automação com IDs estáveis, gestos de edição, estado versionado, restauração de presets e múltiplas instâncias independentes. Não dependa de rede durante o uso.

No callback de áudio, evite alocação, locks, I/O e chamadas à interface. Pré-aloque memória, suavize alterações, trate denormais e mudanças de sample rate. Transfira telemetria sem bloquear e descarte dados visuais em excesso. A janela fechada não pode alterar o áudio. Exiba somente medições reais. Teste mono e estéreo em 44,1, 48 e 96 kHz com blocos de 1, 64, 257 e 1024 amostras, inclusive tamanhos variáveis. Use silêncio, impulsos, senos, rajadas e automação extrema. Verifique valores finitos, estabilidade, reset, bypass, persistência e independência entre instâncias.

## Contrato comum de compressão Clean v1

Implemente localmente em namespace vtt::clean_v1, separado dos wrappers. Se já existir uma implementação compatível, reutilize-a. Exponha prepare(sampleRate, maxBlock, channels), reset() e process(float* const* audio, int numSamples, const Params& params) in-place, com Params contendo floats thresholdDb, ratio, kneeDb, attackMs, releaseMs. O núcleo usa apenas sinal interno, sem makeup, mix ou lookahead. A suavização dos parâmetros fica no wrapper. Documente o contrato para integração futura. Não espere a outra tarefa.

Para cada amostra, use o maior valor absoluto entre canais. Defina x = 20 log10(max(pico, 1e-9)) − thresholdDb, s = 1 − 1/ratio e k = kneeDb. Com k = 0, a redução alvo é s × max(0, x). Para k > 0, use zero abaixo de −k/2, s × (x + k/2)² / (2k) dentro do joelho e s × x acima de k/2. Suavize a redução positiva em dB, iniciada em zero, com a = exp(−1 / (0,001 × tempoMs × sampleRate)) e GR = a × GR_anterior + (1 − a) × alvo. Use ataque quando o alvo crescer acima da GR anterior, release no restante. Aplique 10^(−GR/20) igualmente aos canais. Tempos estritamente positivos.

Teste de referência obrigatório no núcleo a 48 kHz, threshold −18 dBFS, ratio 4, knee 0, ataque 10 ms e release 100 ms. Gere 48.000 amostras constantes a −6 dBFS seguidas de 48.000 a −30 dBFS. Após 480 amostras, espere 5,689 dB de redução. No fim do primeiro segundo, 9 dB. Após as primeiras 4.800 amostras da segunda parte, 3,311 dB. Tolerância de 0,02 dB. Repita com blocos diferentes e exporte CSV dos pontos medidos. Garanta ganho unitário com ratio 1 após reset. Compare a saída com uma referência matemática independente.

## Critério de entrega

A cada etapa, rode os testes disponíveis, investigue erros e repita. Mantenha um registro curto do progresso e retome do último ponto verificado se houver interrupção. Se faltar SDK ou ambiente gráfico, prossiga com testes isolados do motor e demais verificações possíveis. Execute pluginval se disponível. Inspecione capturas reais nos tamanhos mínimo e padrão, corrigindo cortes e sobreposições. Nunca apresente testes não executados como aprovados.

Entregue código, testes automatizados, CSV, presets, instruções reproduzíveis de compilação e uso, binários e capturas quando gerados. Informe caminhos, comandos executados, resultados, falhas e o que ainda precisa de audição em DAW. Priorize concluir funções essenciais antes de extras. Não deixe controles decorativos ou falsas simulações.
