# Voz nativa no Windows

A voz nativa é selecionada automaticamente no desktop Windows x64, sem opção
experimental ou aviso de troca de motor. Preferências antigas de opt-out deixam
de desabilitá-la; a web também ativa o motor nos desktops antigos que oferecem a
ponte. Web, macOS, Linux e desktops sem os binários usam voz web. As estatísticas
para nerds mostram o motor efetivamente usado na chamada.

O processo Rust `cuescord-voice.exe` carrega a DLL adjacente de libwebrtc e
libmediasoupclient. Ele controla WASAPI, filtros, Opus, ICE/DTLS/SRTP e reprodução.
PCM não atravessa Electron nem AudioWorklet. Câmera e compartilhamento, inclusive
seu áudio, continuam no renderer. O código Cuescord usa MIT; as bibliotecas mantêm
suas licenças. O backend C++ adapta APIs C++; não reimplementa WebRTC em Rust.

## Organização e contrato

- `native/voice/src/protocol.rs`: comandos tipados, versão e limites.
- `native/voice/src/backend.rs`: FFI e propriedade/destruição da DLL.
- `native/voice/src/main.rs`: pipes limitados e liberação ao perder o pai.
- `native/voice/cpp/engine.cpp`: threads, mídia, sinalização e ciclo de vida.
- `native/voice/cpp/audio_devices.hpp`: seleção e recuperação de dispositivos.
- `native/voice/cpp/audio_gate.hpp`: mute, PTT, VAD, ganho e medição na captura.
- `native/voice/cpp/voice_auto_gain.hpp`: AGC2 com margem interna e proteção da conversão normalizada.
- `native/voice/cpp/voice_dynamics.hpp`: rampas de ganho e limitador com antecipação de 5 ms.
- `native/voice/cpp/voice_mixer.hpp`: volume e reforço das vozes recebidas.
- `native/voice/cpp/voice_source_gain.hpp`: ganho protegido por participante antes da conversão PCM16.
- `native/voice/cpp/voice_activity.hpp`: análise de atividade sem alterar o PCM enviado.
- `native/voice/cpp/audio_capture_observer.hpp` e `voice_signal_metrics.hpp`: agregados por etapa, sem gravação.
- `native/voice/cpp/audio_endpoint.hpp` e `voice_diagnostics.hpp`: inspeção de endpoints e exportação dos campos permitidos.
- `native/voice/cpp/voice_health.hpp`: medição e recuperação limitada da qualidade.
- `native/voice/cpp/audio_priority.hpp`: prioridade do processo de voz e registro MMCSS na thread de áudio.
- `native/voice/cpp/capture_hold.hpp`: mantém o microfone aberto enquanto uma sala é fechada para entrar em outra.
- `electron/voice/`: autorização, consulta de dispositivos e ciclo do processo.
- `renderer/native-voice.ts`: contrato IPC do produtor, usado pelos testes do host.
- A aplicação web base é dona da sessão, cancelamento e recuperação ICE. Ela
  define suas capacidades opcionais e não importa a implementação do desktop.

O contrato público mantém nomes/unidades da web: mute/deafen/PTT, modo de entrada,
atividade automática/manual, limiar 0–100 e volumes 0–200. IDs WASAPI e IDs web
são persistidos separadamente. Deafen fecha o microfone e silencia somente voz.
Volume geral da chamada e volume por participante são aplicados no nativo. O
reforço de vozes baixas preserva a opção da web: +6 dB, com proteção de picos e recuperação de ganho
em 80 ms. O limitador final do mix conserva 1 dB de margem. As implementações DSP
da web e nativa não produzem amostras idênticas; escolhas e unidades são comuns.

O push to talk global no Windows recebe o estado de teclado/mouse do processo
principal do desktop, sem depender do foco da janela ou da entrega de eventos
pelo renderer. A liberação prevalece sobre controles atrasados; impossibilidade
de entregar a liberação encerra o helper. A configuração exige interface web
compatível. Consulte [PUSH-TO-TALK.md](PUSH-TO-TALK.md) para contrato e aceite.

## Volume do computador

Entrar, sair, silenciar ou reconectar a voz nativa não deve modificar o volume
do Windows nem dos demais aplicativos. Ganho de entrada/saída, AGC2 e reforço de
vozes operam nas amostras da chamada; não escrevem volume do endpoint, mixer de
outros processos ou a preferência global de comunicações do Windows.

O ADM2 do WebRTC fixado abre **captura e reprodução** com
`AudioCategory_Communications`, o que pode acionar a redução automática dos
demais sons ao entrar em chamada. `windows-audio.cmake` compila uma substituição
da implementação completa de `CoreAudioBase`, da mesma revisão do SDK, trocando
somente a configuração das propriedades por `audio_session.hpp`. Os dois fluxos
usam `AudioCategory_Other` antes de inicializar o cliente em modo compartilhado.
A política também passa pelas reinicializações manuais e automáticas de áudio.
A seleção do headset/dispositivo de comunicação escolhido pelo usuário continua
independente dessa categoria. AEC e os filtros de voz do Cuescord continuam ativos
conforme as preferências; a categoria pode alterar os efeitos de áudio do driver.

Na reprodução, depois de inicializar WASAPI e antes de iniciar o fluxo, a política
também solicita `IAudioClientDuckingControl` e aplica
`AUDIO_DUCKING_OPTIONS_DO_NOT_DUCK_OTHER_STREAMS`. Esse controle pertence somente
ao fluxo do Cuescord e impede que ele reduza os demais sons. A categoria `Other`
isoladamente não impediu a queda observada no Windows 11 deste equipamento.
A proteção é reaplicada nas reaberturas. Windows anteriores ao suporte desse
serviço (`E_NOINTERFACE`) continuam usando a categoria `Other`; outros erros
interrompem a inicialização antes de começar a reprodução.

Fonte e cabeçalho de ABI têm hashes validados no build. O objeto substituto usa
o layout release do SDK (`NDEBUG`). A origem, licença e cuidados de atualização
estão em `native/voice/upstream/README.md`. Não é suficiente chamar
`IAudioSessionControl2::SetDuckingPreference` na sessão do Cuescord: essa API
protege a sessão que receberia a redução, não remove a causa nos outros programas.
Não alterar `UserDuckingPreference`, os volumes ou os dispositivos padrão do usuário.

Referências:
[categorias de áudio e políticas de comunicação](https://learn.microsoft.com/en-us/windows/win32/coreaudio/communications-audio-format-capabilities),
[desativação da atenuação na sessão que a recebe](https://learn.microsoft.com/en-us/windows/win32/coreaudio/disabling-the-ducking-experience).

## Transporte e processamento

O renderer mantém autenticação e os comandos existentes Socket.IO. Antes de abrir
o motor, o bootstrap precisa anunciar `voiceTransportProtocol: 1`. Servidores
anteriores usam voz web. `create-transport` acrescenta `purpose: "voice"`
a um único par adicional por participante; `consume` recebe seu `transportId`.
Identidade, autorização, idempotência, unicidade do microfone, consumer inicialmente
pausado, eventos de mute e limpeza permanecem compartilhados com a web. O par de
voz recusa vídeo e áudio compartilhado.

`patch-mediasoup.cmake` adapta a revisão fixada: descoberta de capacidades só de
áudio e objetos RTCIceServer completos, incluindo URLs múltiplas e credenciais TURN.
O build verifica o contexto do patch. A renovação mantém o contrato ICE da web.

O microfone oferece as mesmas escolhas da web: RNNoise, redução padrão do WebRTC
ou supressão desligada. A escolha existente é preservada, inclusive ao ligar ou
desligar o conjunto de melhorias. AEC e AGC continuam independentes. O RNNoise é
aplicado depois de AEC e antes do AGC2, medição, VAD, mute/PTT e ganho de entrada.
AGC2 tem margem de 6 dB, ganho adaptativo máximo de 18 dB e subida limitada a
3 dB/s. Roda em uma etapa APM pública separada, sem aplicar AEC ou supressão de
ruído novamente. Antes dessa API, o sinal é atenuado em 18,0618 dB (fator 1/8);
os alvos de fala e ruído são deslocados pelo mesmo valor. A atenuação é revertida
em float depois do AGC, antes do limitador final. Com ganho adaptativo máximo de
18 dB e entrada protegida em -1 dBFS, o sinal interno continua abaixo do teto da
API mesmo numa passagem abrupta de fala baixa para alta. Não há atraso adicional
por esse ajuste. O ganho manual de até 200% passa por um limitador de picos que
varia a atenuação por amostra, com antecipação de 5 ms. Isso protege a saída
digital; saturação que já ocorreu no microfone/driver não pode ser desfeita.
Quando RNNoise está ativo, a supressão do WebRTC fica desligada para não filtrar
duas vezes. Compartilhamento de tela e seu áudio não passam por esse caminho.

O nativo usa a revisão upstream `70f1d256acd4b34a572f999a05c87bf00b67730d` da
linha RNNoise 0.2 e o **modelo completo**, SHA-256
`0a8755f8e2d834eff6a54714ecc7d75f9932e845df35f8b59bc52a7cfe6e8b37`.
Código e modelo têm downloads e hashes separados em `rnnoise.cmake`; os pesos
são compilados na DLL. Não há download ou arquivo de modelo carregado na chamada.
Não usa o modelo `little`. O pipeline é mono, 48 kHz, blocos de 480 amostras.
CPU/OS selecionam AVX2/FMA, SSE4.1 ou baseline sem exigir AVX2 do equipamento.

A versão web mantém seu RNNoise WASM original. O nativo usa treinamento mais
recente: opções e comportamento são compatíveis, mas não promete saída idêntica
amostra a amostra. DeepFilterNet também suporta voz em 48 kHz; não foi escolhido
como padrão sem comparar qualidade, atraso e carga nos equipamentos afetados.
Melhor qualidade não pode ser estabelecida apenas pela data ou nome do modelo.
Referências: https://github.com/xiph/rnnoise e https://github.com/Rikorose/DeepFilterNet.

VAD automático usa modo 2, normaliza somente uma cópia para análise antes de
RNNoise/AGC, com ganho máximo de 32 vezes, e exige confirmação neural de fala.
Mantém reserva de 30 ms para o início e retenção de 300 ms. Manual mantém o limiar
e 200 ms. Manual/PTT não acrescentam essa reserva, mas o buffer fica aquecido
para mudanças de modo não inserirem silêncio. Mute, deafen e liberação do PTT
descartam a reserva e o histórico dos filtros. O áudio recebido durante mute
não alimenta filtros com estado nem reaparece ao desmutar.
Com supressão nativa/desligada, o classificador automático analisa uma cópia;
isso não ativa outro filtro no áudio transmitido. Com RNNoise ativo, a mesma
inferência é reutilizada. Sobrecarga persistente desativa o modelo e aparece no
diagnóstico. Manual/PTT com supressão desligada não executa essa classificação.
O compressor de reprodução continua específico da voz web.

### Suavização de ganho e prevenção de estalos

O corte por atividade de voz abre e fecha com rampas lineares de 10 ms, depois da
retenção de 300 ms no automático ou 200 ms no manual. Ganho de entrada, saída e mudanças do reforço de
voz também usam rampas de 5 ms. Mute, deafen, volume zero e soltar PTT silenciam
imediatamente e descartam as amostras pendentes; reabrir não reproduz a cauda
anterior. As indicações de transmissão incluem a cauda audível do corte natural.

O limitador antecipa picos em 5 ms usando buffers fixos. Calcula a atenuação
necessária por amostra, mantém o mínimo numa janela e suaviza esse mínimo com
uma média móvel. Cada termo da média inclui o limite da amostra que está saindo
do buffer; assim, a suavização não permite que um pico curto ultrapasse a margem
de 1 dB. A recuperação de ganho tem constante de tempo de 80 ms. O ganho e o
atraso são comuns aos dois canais, para conservar a imagem estéreo. Mudanças de
formato limpam o histórico. Não há alocações ou locks no processamento.

O RNNoise mantém headroom em float e pode preservar parte da fala limpa usando
uma cópia seca alinhada aos 20 ms do modelo fixado. Um limiter protege a entrada
normalizada do AGC; a margem interna também impede saturação causada pelo próprio
ganho adaptativo. O limiter final mantém o teto de -1 dBFS. O ganho por
participante fica em 1 no SDK e é aplicado em float com proteção própria antes
de converter para PCM16. Mudanças de processamento são suavizadas em 5 ms sem
reiniciar um limiter audível. Isso não recupera saturação anterior ao aplicativo.

`processingDiagnostics` versão 1 distingue `captureDevice` antes do WebRTC,
`captureInput` após AEC/NS, processamento, saída protegida e reprodução. Exporta
RMS/pico, contadores de nível excessivo, zeros e saltos, limiters e decisões/custo
do detector. Formato do PCM observado e formato compartilhado inspecionado do
endpoint são campos distintos. `audioDevices` distingue seleção explícita,
padrão e fallback. Campos sem observação ficam ausentes; nenhum PCM ou ID de
dispositivo é exportado. Uma lacuna ou amostra próxima do limite não diagnostica
sozinha um estalo ou falha USB.

Os campos opcionais `autoGainApiHeadroomDb`, `autoGainApiPeakDbfs` e
`autoGainApiFullScaleSamples` medem a margem, o maior pico e as amostras no limite
da API do AGC, antes de restaurar a escala. Ficam ausentes até observar um bloco
com AGC. A versão do diagnóstico continua 1 e clientes antigos podem omiti-los.
Depois da restauração, `captureProcessed.nearFullScaleSamples` pode crescer com
picos em float acima de 0 dBFS sem que tenham sido cortados; confira a etapa da
API e `captureOutput` para distinguir margem em float de saturação irreversível.

A revisão m140 fixada usa hard clipping no limitador interno do AGC, antes da
saída normalizada. Limitar somente a saída final não desfaz esse achatamento.
A proteção usa a API existente e conserva os objetos/ABI originais do SDK.
Referência: [limitador da revisão do SDK](https://webrtc.googlesource.com/src/+/36ea4535a500ac137dbf1f577ce40dc1aaa774ef/modules/audio_processing/agc2/limiter.cc).

A antecipação acrescenta 5 ms à captura sem AGC e 10 ms com AGC, incluindo sua
proteção de entrada, mais 5 ms à reprodução, além das latências existentes e da reserva de
30 ms do VAD automático. O comportamento independe das divisões dos callbacks;
o limitador recebe o sample rate real da captura/reprodução, entre 8 e 48 kHz.
Os contadores de limitação consideram a menor atenuação aplicada em cada bloco.

Referências de projeto:
[rampas contínuas de parâmetros na especificação Web Audio](https://www.w3.org/TR/webaudio-1.0/#dom-audioparam-linearramptovalueattime),
[suavização de parâmetros no JUCE](https://docs.juce.com/master/classjuce_1_1SmoothedValue.html),
[Hämäläinen, DAFx-02: controle suave de limitadores sem clipping](https://www.dafx.de/paper-archive/2002/DAFX02_Hamalainen_smoothing_peak_limiters.pdf).
O filtro de mínimo/média é uma adaptação própria da ideia de antecipação e
estatísticas de ordem; não reproduz literalmente o algoritmo completo do artigo.

## Resiliência

Uma sessão com ID aleatório pertence ao frame principal da origem confiável.
Subframes e outras origens são recusados. A página não fornece executáveis,
caminhos, plugins, comandos de sistema ou cookies ao motor. Dependências são
baixadas somente durante o build; não há gravação ou telemetria do helper.

Mensagens limitadas a 1 MiB; até 64 operações pendentes, 64 comandos, 32 pedidos de
sinalização e 256 eventos. Medição é descartável sob carga; excesso de sinalização
encerra a sessão. Inicialização/operação/conexão têm prazos de 10–12 segundos.
Mute/PTT usam controles atômicos. Processamento de cada bloco não faz I/O,
alocação de memória ou espera por sinalização.

Web e nativo usam a mesma recuperação por direção do transporte. Uma desconexão
recebe 4 s de tolerância; estado ICE `failed` começa a recuperação imediatamente.
O renderer renova a configuração ICE/TURN autenticada e pede `restart-ice` para o
transporte da sessão. Tokens de conta e cookies permanecem no renderer. Cada
episódio permite até três tentativas, com 1 s entre rodadas ICE que falharam e
um único prazo total de 30 s. Uma nova tentativa não reinicia esse prazo. Eventos
repetidos também não adiam a recuperação. Sair cancela pedidos, timers e eventos;
uma resposta tardia não pode reabrir a sessão. Uma conexão já estabelecida pode
aguardar esse período ao instalar outro consumer; a conexão inicial mantém 12 s.

Falha do RNNoise, formato incompatível ou dez blocos seguidos acima de 8 ms de
processamento ativam redução WebRTC sem derrubar a chamada. A mudança de APM
ocorre na thread de controle. Status informa `loading`, `rnnoise`, `fallback`,
`native` ou `off`; nunca anuncia RNNoise ativo apenas pela preferência salva.
Trocar o filtro reinicializa o estado sem alocação por bloco. O diagnóstico
inclui revisão/modelo, quantidade de blocos e tempos médio/máximo, sem PCM.

`noiseSuppressionModes` anuncia a capacidade nova no desktop. Uma web nova omite
`noiseSuppressionMode` para desktops anteriores, que rejeitam campos novos, e
mantém a redução WebRTC deles até atualizar. O protocolo público continua v1.

Saída, navegação completa, falha do renderer, timeout de mídia/controle e fechamento
encerram o helper. EOF também libera recursos. Timeout de estatísticas/dispositivos
rejeita somente a consulta; não encerra a voz. Consultas simultâneas de dispositivos
fora da chamada compartilham um helper temporário, e a abertura da chamada aguarda
sua liberação. Durante a sessão, as consultas usam o helper da chamada. A ponte
antiga é serializada pelo renderer para preservar a mesma ordem de propriedade.

### Troca de sala

`roomReuseProtocol: 1` no READY anuncia que o backend muda de sala sem reiniciar o
processo (bit 4 de `cuescord_voice_capabilities`). O campo é adicional: sem ele o
comando é recusado, e uma web que não o conhece continua abrindo um helper por sala.

`leave-room { keepCapture }` fecha produtor, receptores e transportes e descarta o
`Device` do mediasoup, os volumes por participante e o orçamento de reparo da captura.
Permanecem a factory, os dispositivos escolhidos, o processamento e os controles. A
resposta traz `captureKept` e um **novo `sessionId`**, trocado na posição exata da
resposta no fluxo do helper: eventos anteriores levam a identidade antiga, os seguintes
a nova. Comandos e `close` com a identidade antiga não alcançam a sala seguinte.

O pedido vale assim que chega, mesmo com a thread de controle ocupada: fecha o gate,
falha os pedidos de sinalização pendentes e recusa os comandos da sala que ainda estavam
na fila. Entre salas não há transporte, e o gate entrega silêncio e descarta o áudio
retido; só reabre depois que a próxima sala confirma o produtor. Mute, deafen e PTT
continuam sendo aplicados durante a troca.

O WebRTC pararia a captura com o último envio. Com `keepCapture: true`,
`capture_hold.hpp` ignora somente essa parada; todas as outras chegam ao dispositivo. Sem
um novo produtor em 5 s o helper fecha o microfone, inclusive se a pessoa entrou apenas
para ouvir. Com `false` ele fecha na hora. O processo principal encerra um helper que
não consiga sair da sala ou que fique 30 s sem carregar outra. Sair da chamada, navegação
e falhas continuam encerrando o processo imediatamente, também durante a troca.

Durante a sessão nativa, a ponte desabilita background throttling no WebContents,
para manter sinalização autenticada e timers de recuperação quando minimizado.
Ao encerrar, restaura a configuração anterior.

O helper de voz aplica `HIGH_PRIORITY_CLASS` antes de iniciar seus workers de
controle, filtros, codecs e RTP. A prioridade Alta vale somente para esse processo,
inclusive com a janela minimizada, e é restaurada ao destruir o motor. Não usa
prioridade de processo Realtime, reserva de CPU, afinidade fixa ou configuração
persistente do Windows. A interface Electron mantém sua classe de prioridade.
Uma recusa do Windows não impede abrir a chamada; `processPriorityClass` nos
stats informa a classe efetiva e `processPriorityError` registra a falha de
aplicação. Captura e reprodução continuam usando o MMCSS descrito abaixo.

Falha libera a sessão anterior e reconecta com voz nativa, preservando mute/deafen.
Após três falhas seguidas, a recuperação usa voz web como último recurso. Uma
chamada nativa estável por 60 s restaura o orçamento; entradas curtas que voltam
a falhar não criam um ciclo infinito. Nova entrada manual também restaura o
orçamento. O motivo da falha entra no diagnóstico local. Conexão tem prazo; ICE
conectado/completo cancela o prazo. Desconexão persistente tenta recuperar ICE
antes de reconstruir a sessão nativa; o helper anterior é revogado primeiro.

As salas usam Opus mono a 48 kHz, FEC e DTX, com perfis 32/64/96/128/256 kbit/s.
O SDP permite até 256 kbit/s; o limite efetivo do encoder segue a sala e pode
subir/descer durante a chamada, sem abrir outro microfone. O bootstrap anuncia
`audioQualityProtocol: 1`; mudanças consultam `room-audio-quality` autorizado,
com fila que preserva o último valor. Desktops antigos reconectam para aplicar
a nova qualidade. `voiceQualityProtocol: 1` no READY negocia esses controles.

A qualidade da sala é o teto por microfone. Web e nativo habilitam `adaptivePtime`
e prioridade de mídia alta (4), permitindo ao controlador do WebRTC reduzir o
bitrate abaixo desse teto conforme o feedback de rede e aumentá-lo na recuperação.
Não há um segundo controlador concorrente calculando limites por timer. O nativo
aplica e verifica os parâmetros depois de criar o sender: os campos de criação
do transceiver, sozinhos, não asseguram sua aplicação. Mudanças do perfil mantêm
a adaptação. O diagnóstico informa o teto, o bitrate alvo do encoder e os valores
efetivamente aplicados de adaptação/prioridade.

`networkPriority` permanece `low`, o valor padrão; uma prioridade DSCP diferente
desabilita a alocação adaptativa de áudio nesta implementação WebRTC. A prioridade
de mídia vale dentro do transporte, sem reservar banda entre o helper nativo e o
vídeo do renderer. FEC e o jitter buffer ajudam com perda/atraso, sem garantir
qualidade em qualquer rede.

Essa adaptação atende o envio individual. Um participante com pouco download
ainda recebe os fluxos Opus publicados pelos demais: o SFU não cria outra versão
com bitrate menor. Adaptar a recepção requer uma variante de áudio ou mix no
servidor, com novos contratos; reduzir o microfone do ouvinte não resolve isso.

O servidor valida o perfil declarado do microfone antes de produzir. No transporte
dedicado nativo também limita o bitrate recebido, com 16 kbit/s de margem para
overhead. Esse mecanismo orienta o congestion control; o SFU não transcodifica
Opus nem garante um limite exato em cada pacote. O transporte web que carrega
vídeo/tela não recebe um teto global de voz. Eventos de canal chegam aos nós
regionais; a renovação de autorização também envia a qualidade atual para corrigir
um evento perdido, sem chamadas extras ou extensão indevida das permissões.

WASAPI reinicia após notificações de dispositivo. O processo pede execução sem
EcoQoS e respeito aos timers, sem alterar prioridade global, firewall ou políticas
de energia. Captura e reprodução registram MMCSS `Pro Audio` na própria thread,
com revogação nessa thread ao encerrar. Se o SDK já registrou a thread, o retorno
Windows `ERROR_THREAD_ALREADY_IN_TASK` é reconhecido como prioridade herdada;
o Cuescord não revoga um registro que pertence ao SDK. Sucesso, herança e erros
reais Windows entram no diagnóstico.

Após aquecimento de 10 s, três janelas completas de 2 s com captura abaixo de 85%
do relógio esperado ou mais de 5% de blocos atrasados acima de 40 ms reiniciam
somente a captura WASAPI e o processamento, preservando o transporte. Receptores
com fluxo contínuo, mais de 15% de amostras ocultadas ou 5% aceleradas, e perda
de pacotes abaixo de 3%, solicitam um consumer novo ao servidor autenticado.
Ele recebe outro MID/decoder e só é retomado depois da instalação local.
Silêncio, DTX, remetente pausado, ausência/reinício de contadores e janelas atrasadas
não justificam reparos. Perda real de rede é diagnosticada sem reiniciar o decoder.
Há no máximo dois reparos por caminho/sessão, intervalo mínimo de 30 s; falha ou
esgotamento solicita reconstrução da sessão, dentro do orçamento de recuperação
nativa. Filtros e configurações permanecem comuns.

Estatísticas usam milissegundos como RTCStatsReport web e entram nos filtros de
diagnóstico existentes, com referências
prefixadas para não colidir com vídeo. O ZIP registra motor, blocos e proteção de
energia, prioridade MMCSS, gaps da captura, AGC, limitação de picos e reparos;
não exporta SDP, credenciais ou áudio.
Janelas degradadas registram também os deltas de amostras, ocultação, aceleração,
pacotes e perda usados pelo detector, com duração da janela e indicação de rede
degradada. Esses contadores adicionais ficam no histórico local do ZIP, sem IDs.

O indicador de AGC representa o último bloco processado, sem alternar para
inativo enquanto o próximo bloco é calculado. `autoGainFrames` conta blocos
processados com sucesso; `autoGainErrors` registra falhas reais. A leitura
concorrente do diagnóstico é coberta pelo teste do gate.

## Build e aceite

Node conforme `.nvmrc`, Rust 1.94.0, Visual Studio C++ Build Tools e CMake.
Windows Server 2022 usa 7-Zip para extrair o SDK; `tar` recente serve como alternativa
local quando suporta LZMA. Os runners de CI já incluem 7-Zip.
`pnpm native:build` verifica hashes, compila e testa C++/Rust.
`VoiceNoiseTests` verifica modelo, silêncio, redução de ruído estacionário,
saída finita, bypass, reinicialização e formato incompatível. O teste mede o
tempo de processamento; ruído sintético não comprova qualidade de fala real.
`VoiceGateTests` cobre RNNoise + AGC + ganho de 200%, mute/PTT, sobrecarga do filtro,
rampas de abertura/fechamento e descarte da cauda ao soltar PTT. Também cobre
transições abruptas entre níveis baixos/altos, margem na API interna do AGC e
preservação de picos em float até o limitador final.
`VoiceGateTests` também cobre a troca de sala: silêncio com PTT pressionado, descarte do
áudio retido, mudança de formato sem desativar o RNNoise e a captura mantida aberta.
`VoiceQualityTests` cobre continuidade por amostra, callbacks com tamanhos distintos,
picos de uma amostra, áudio aleatório, estéreo e mudanças de formato em 8–48 kHz,
além de margem, mix/deafen e recuperação com
silêncio, perda de rede, aceleração persistente e contadores reiniciados.
Também verifica a aplicação real de prioridade Alta, a classe vista por um
worker novo e a restauração da prioridade anterior no Windows.
`VoiceAudioSessionTests` verifica categoria sem atenuação em entrada/saída e
reaberturas, propriedades de processamento, propagação de erro e ausência de
operações de dispositivo/volume. Também verifica a proteção do fluxo de reprodução,
a liberação do serviço e a compatibilidade com Windows sem esse serviço.
É um teste com cliente WASAPI simulado; não
substitui a observação do mixer numa chamada real.
Rust/C++ ligam estaticamente o runtime C, sem exigir instalação separada do
Visual C++ Redistributable. O build seleciona explicitamente Rust 1.94.0.
`pnpm desktop:build:win` exige o motor e inclui seus avisos no instalador.
`pnpm desktop:check` e `pnpm test` verificam a ponte e sua revogação. Em desenvolvimento,
sem compilar os binários, a voz web continua disponível.

Os testes de recuperação cobrem rodadas ICE falhadas, tentativas limitadas,
prazo total, cancelamento e eventos repetidos. O runner usa remoção de tipos do
Node 22 para testar diretamente o código compartilhado, sem outra implementação.

`CUESCORD_NATIVE_BUILD_OUTPUT` permite compilar para uma pasta isolada quando o
desktop de teste estiver usando a DLL em `.cache/native-voice/bin`. Isso evita
encerrar uma chamada para substituir um arquivo carregado. Builds de release
usam a pasta padrão e incluem `RNNOISE_NOTICES.txt` junto aos demais avisos.

WebRTC m140.7339 vem de `crow-misia/libwebrtc-bin` 140.7339.2.0, um pacote de
mantenedor terceiro, não um binário oficial Google. Libmediasoupclient usa
`b9602ba50477d9a22b673fc3e6b5abff16c02deb`; libsdptransform usa 1.2.10. URLs/hashes
ficam no build e Rust usa Cargo.lock. Atualizações exigem validar ABI, patch,
licenças e chamada real. Cache `.cache` é ignorado pelo Git.

Aceite antes de habilitar amplamente: dois desktops, mute/PTT, volumes, câmera/tela
simultâneos, troca e desconexão de dispositivo, perda de rede, morte do helper,
suspensão e jogo carregando com app minimizado por pelo menos 30 minutos. Conferir
aproximadamente 100 blocos por segundo e ausência de voz acelerada. O teste local
não substitui esse aceite nos equipamentos onde o problema original ocorre.

Para aceitar a correção de volume, manter música/vídeo em outro aplicativo e
observar seu volume e o volume do dispositivo antes/durante/depois de uma chamada
nativa. Cobrir entrada, saída, mute/deafen, troca de dispositivo e reconexão, com
um interlocutor real. Usar a preferência de comunicações já configurada pelo
usuário; não desativar globalmente a redução para fazer o teste passar. Registrar
o motor efetivo e o modelo/driver do headset. Fones Bluetooth podem trocar perfil
ao abrir o microfone, o que exige distinguir alteração de perfil da atenuação.

Validação local em 08/10/2026: backend Windows x64 compilado com a substituição,
quatro suítes C++, 110 testes do desktop e 26 testes de interface no Electron/Chromium
aprovados; geração/sintaxe do preload aprovadas. A DLL real inicializou WASAPI/factory,
enumerou dois endpoints e encerrou sem abrir captura ou reprodução. Esse smoke test verifica carregamento
e ciclo de vida; o aceite auditivo da chamada real permanece pendente.

Validação local em 09/10/2026: instalador Windows gerado com proteção explícita do
fluxo de reprodução; quatro suítes C++, testes Rust, 110 testes do desktop,
28 testes de interface e dois testes de extração/staging no Electron aprovados.
O serviço de ducking do cliente WASAPI real aceitou a proteção. A instalação local
foi conferida contra os 107 arquivos do pacote, preservando perfil e cópia de
recuperação. Numa chamada real com Arctis Nova 7 USB e Discord encerrado, o usuário
confirmou que música/vídeo de outro aplicativo manteve volume normal. Uma amostra
com reprodução nativa ativa e silenciosa também apresentou razão próxima de 1
entre o pico do Edge e o pico da saída, em vez da redução anterior para 0,126.
Esse aceite local não substitui os testes amplos de resiliência em outros PCs.

Para aceitar a suavização, repetir a chamada nos equipamentos onde os estalos
foram ouvidos, alternando atividade manual/automática e PTT, filtros e reforço de
voz. Comparar com PTT sem processamento, que o usuário relatou como limpo. Os
testes de continuidade e sinais sintéticos validam os mecanismos corrigidos;
não estabelecem a qualidade perceptiva do RNNoise/AGC nem comprovam a eliminação
de todos os estalos na chamada real.
