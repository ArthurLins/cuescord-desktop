# Changelog

## 0.4.19

- No macOS, a janela deixa de usar a barra de título do sistema: os botões nativos ficam sobre a faixa superior do próprio aplicativo, que também move a janela.
- O ícone da barra de menus do macOS passa a ser monocromático, no tamanho padrão e adaptado ao tema claro ou escuro, com variações para chamada e microfone desativado.
- O ícone do Dock segue a grade de ícones do macOS, com a mesma margem dos demais aplicativos.
- Pacotes macOS de pull requests recebem assinatura ad hoc, sem certificados, para que a verificação de assinatura também valha antes do merge.
- Windows e Linux não mudam de comportamento.

## 0.4.18

- Atualiza o Electron de 44.5.0 para 44.13.3, com as correções acumuladas de Chromium, V8 e WebRTC da linha 44.
- Inclui a mitigação do Electron para os certificados intermediários comprometidos da eMudhra (GHSA-jr5w-w6x2-84p9).
- Mantém o motor de voz nativo do Windows, a ponte com a interface web e o fluxo de atualização sem mudanças. O aceite em chamada real com o novo runtime continua necessário.

## 0.4.17

- Troca de sala no Windows x64 reaproveita o motor de voz em execução, sem abrir outro processo nem reiniciar o microfone, com interface web compatível.
- Entre uma sala e outra, o microfone pode ficar aberto por até 5 segundos, silenciado e sem transporte; sair da chamada o fecha imediatamente. Se o motor não conseguir deixar a sala, ele é encerrado.
- Cada sala recebe uma identificação própria, para que eventos atrasados da anterior não alcancem a seguinte.
- Preserva a margem de pico do ganho automático e expõe diagnósticos de clipping na captura.
- Mantém a compatibilidade com interfaces web anteriores, que continuam abrindo um motor por sala. O aceite em chamada real entre pessoas e com headset continua necessário.

## 0.4.16

- Protege os picos antes do ganho automático e do volume por participante, mantendo a margem de saída de -1 dBFS e suavizando mudanças de modo para reduzir clipping e estalos.
- Preserva detalhes de fala limpa no RNNoise com sinais alinhados e melhora a detecção automática de fala baixa, com análise separada, confirmação neural e retenção de 300 ms.
- Mantém mute, deafen e liberação do PTT imediatos, sem reproduzir áudio retido ao reabrir o microfone.
- Expõe diagnósticos por etapa de captura e reprodução, decisões do detector, custo do processamento e seleção/formato dos dispositivos, sem gravar voz ou exportar IDs.
- Inclui regressões de sobrecarga, ganho de 200%, transições, privacidade e ciclo de vida, além de comparações locais com seis vozes humanas. O aceite no headset e jogo afetados continua necessário.

## 0.4.15

- Aplica prioridade Alta automaticamente ao processo separado de voz no Windows x64, favorecendo filtros, codecs e transporte quando um jogo disputa CPU, inclusive com o cliente minimizado.
- Preserva a prioridade multimídia Pro Audio na captura e reprodução, sem alterar bitrate, afinidade, registro ou configurações globais; restaura a classe anterior ao encerrar o motor.
- Informa a classe de prioridade efetiva e eventuais erros do Windows nos stats nativos, sem impedir chamadas quando o sistema recusa a elevação.
- Valida a prioridade real no Windows, o ciclo de vida dos workers e a restauração da classe anterior; mantém a compatibilidade dos demais sistemas.

## 0.4.14

- Suaviza as mudanças de ganho e a abertura/fechamento por atividade de voz para reduzir estalos; o limitador passa a acompanhar picos por amostra com antecipação de 5 ms na captura e na reprodução.
- Mantém mute, deafen, volume zero e liberação do push to talk imediatos, descartando áudio pendente para não transmitir a cauda anterior.
- Adiciona push to talk global no Windows para teclado e os cinco botões do mouse, com interface web compatível, inclusive com o aplicativo minimizado ou oculto na bandeja.
- Envia a liberação diretamente ao motor nativo e impede que comandos atrasados reabram o microfone; troca de atalho, gravação, bloqueio, suspensão e encerramento liberam o estado.
- Amplia testes de continuidade do áudio, isolamento, eventos atrasados e funcionamento da ponte no Electron real.

## 0.4.13

- Corrige a redução do volume de outros aplicativos no Windows quando outra pessoa atende uma chamada nativa do Cuescord, inclusive nos sistemas em que a categoria de áudio sem comunicações ainda acionava atenuação.
- Aplica a proteção explícita de reprodução automaticamente a cada abertura e reconexão da chamada, preservando os volumes dos demais aplicativos e as preferências de áudio do Windows. Versões do Windows sem esse serviço mantêm a categoria de áudio compatível.
- Valida a política com testes de reabertura, erros e compatibilidade, além de chamada real com música/vídeo em outro aplicativo.

## 0.4.12

- Corrige o erro `Invalid package ... app.asar` ao extrair, verificar e preparar a atualização completa no Electron, usando acesso aos bytes reais do arquivo.
- Preserva hashes, proteção contra adulteração e marcas de download da Internet no ASAR e nos módulos nativos adjacentes, sem desativar o suporte ASAR do aplicativo.
- Exige testes do atualizador no Electron real, pelo código-fonte e pelo ASAR empacotado, antes de publicar os pacotes Windows.
- Para sair das versões 0.4.10 ou 0.4.11, instale esta versão uma vez pelo instalador Windows: o defeito está no atualizador já instalado.

## 0.4.11

- Corrige a categoria dos fluxos de captura e reprodução da voz nativa no Windows para não acionar a redução automática do volume de outros aplicativos ao entrar em chamada.
- Aplica a mesma política ao reabrir dispositivos e recuperar o áudio, preservando os volumes e as preferências de comunicação escolhidos pelo usuário.
- Valida a configuração de áudio no build e corrige o encerramento do teste de bandeja no Electron real.

## 0.4.10

- Adiciona atualização completa pelo aplicativo no Windows x64, com confirmação, espera pelo fechamento, reinício automático e recuperação da versão anterior em falha de startup.
- Publica pacote Windows autenticado junto dos instaladores/ZIPs legados; preserva perfil, atalhos, desinstalador e marcas de Internet, com testes de troca e recuperação na pipeline.
- Torna a voz nativa automática no Windows x64 e remove a opção experimental da interface compatível, com o motor atual nas estatísticas para nerds.
- Serializa a consulta de dispositivos com a abertura da chamada e impede que timeouts de diagnóstico encerrem a captura.
- Mantém a sinalização ativa na abertura e recuperação do helper, preservando o agendamento de chamadas em segundo plano.
- Tenta reconstruir a sessão nativa antes do fallback web e registra os motivos de falha no diagnóstico local.

## 0.4.9

- Adiciona RNNoise com modelo completo recente na voz nativa, preservando a escolha de filtro e mantendo AEC e AGC independentes, sem filtrar o áudio do compartilhamento.
- Alinha ganho, atividade de voz, reforço de vozes baixas e volumes com as opções da web; limita picos e registra o processamento efetivamente ativo no diagnóstico.
- Aplica os perfis de qualidade da sala durante a chamada e habilita adaptação individual de bitrate abaixo do teto, recuperando a qualidade quando a banda melhora.
- Recupera ICE por transporte antes de recorrer à voz web, com tentativas e prazos limitados, cancelamento seguro e renovação autenticada da configuração de conexão.
- Registra MMCSS nas threads de áudio e recupera captura ou decoder com degradação persistente, preservando filtros e controles; perdas reais de rede não provocam reparos indevidos de decoder.
- Amplia testes de filtros, controle de ganho, recuperação, cancelamento e contratos; voz nativa permanece experimental e desabilitada por padrão no Windows x64.

## 0.4.8

- Adiciona voz nativa experimental no Windows x64, desabilitada por padrão e habilitável nas configurações de voz fora da chamada, com interface web e servidor compatíveis.
- Processa captura WASAPI, filtros WebRTC, Opus e reprodução em um processo nativo separado, sem transportar PCM pela interface; câmera e compartilhamento continuam no caminho atual.
- Preserva os controles de mute, deafen, atividade de voz, push-to-talk e volumes pelo contrato compartilhado; mantém dispositivos nativos e web separados.
- Limita filas, mensagens e prazos; encerra o motor ao sair, navegar ou perder a sessão e permite recuperação com voz padrão em falhas, preservando mute e deafen.
- Protege o processo de voz contra limitação de energia em segundo plano, recupera dispositivos e monitora o ritmo de captura para detectar degradação persistente.
- Inclui os binários e avisos das dependências nativas no instalador Windows, com versões e hashes fixados e testes de protocolo, áudio e isolamento da ponte.

## 0.4.7

- Desativa a limitação do renderer em segundo plano durante chamadas, inclusive com o microfone silenciado, para proteger o ritmo do áudio ao minimizar ou fechar para a bandeja.
- Restaura a limitação ao sair da chamada, recarregar a página ou encerrar o renderer, mantendo a economia de recursos fora das chamadas.
- Acrescenta testes da política de segundo plano e do avanço do relógio de áudio com a janela oculta no Electron real.

## 0.4.6

- Adiciona áudio de aplicativo e de tela no macOS 13+, com escolha explícita, ScreenCaptureKit e exclusão do próprio Cuescord.
- Compila e assina um capturador isolado com PCM estéreo de 48 kHz; testa conversão, preservação de áudio baixo, concessões e encerramento.
- Expõe a escolha de áudio ao adaptador web para informar quando a captura não foi autorizada ou ficou indisponível.

## 0.4.5

- Corrige o bloqueio do seletor de compartilhamento no macOS: pedidos de tela do Electron não exigem permissão de câmera ou microfone; mantém validação da origem, frame e seleção explícita da fonte.
- Corrige o erro "Object has been destroyed" ao encerrar o aplicativo; interrompe a recuperação e cancela verificações de conexão pendentes sem acessar a janela destruída.
- Acrescenta testes do encerramento no Electron real, conectado, em recuperação e durante tentativas de reconexão.

## 0.4.4

- Corrige as permissões assinadas de microfone e câmera no aplicativo e nos helpers macOS, preservando Hardened Runtime.
- Solicita somente os dispositivos necessários no macOS, reutiliza consentimento concedido e respeita acesso negado pelo sistema.
- Verifica permissões no bundle macOS após o build; acrescenta testes da autorização e da captura de microfone no Electron real.

## 0.4.3

- Releases incluem um ZIP por sistema contendo o instalador Windows, Linux ou macOS; clientes atualizados passam a baixar e extrair o ZIP pelo próprio aplicativo.
- Manifesto Ed25519 autentica separadamente o ZIP e o instalador interno, com SHA-512, limites de tamanho, extração restrita e nova verificação antes da instalação.
- Instaladores diretos continuam publicados para que clientes anteriores possam atualizar, inclusive ao pular versões; assinatura, proteção contra downgrade, confirmação nativa e marcas de Internet/quarentena são preservadas.
- ZIP não substitui assinatura de publicador nem garante remover avisos do SmartScreen/Gatekeeper.

## 0.4.2

- Fechar a janela mantém o aplicativo na bandeja, preservando chamadas e mensagens; o menu da bandeja permite reabrir ou encerrar o cliente.
- Contador de mensagens não lidas no ícone da barra de tarefas do Windows, com indicador `99+` acima de 99 mensagens.
- Ícones de chamada na janela e na bandeja mostram o estado do microfone e voltam ao ícone normal ao desconectar.
- Ponte limitada para o serviço web enviar contagem e estado de chamada, com validação de origem, frame e argumentos; recargas e falhas do renderer limpam estados antigos.
- Testes dos indicadores, isolamento da ponte e ciclo da bandeja no Electron real.

## 0.4.1

- Tela local de recuperação quando o servidor fica indisponível, com retorno automático à última página após a conexão se estabilizar.
- Controles de janela disponíveis durante a recuperação, mantendo o isolamento da página local e sem acesso à captura de áudio ou tela.
- Testes da recuperação no Electron real e documentação do fluxo de publicação e da fronteira de segurança.

## 0.4.0

- Atualização pelo botão da barra Windows ou pelo menu Ajuda, em janela local isolada.
- Releases autenticadas por Ed25519, downloads verificados com SHA-512 e proteção contra downgrade/replay de versões já conhecidas.
- Download com progresso, cancelamento e confirmação nativa antes de abrir o instalador.
- Chave privada local protegida com DPAPI; assinatura das releases independente de certificados Windows/macOS.
- Pipeline publica manifesto assinado junto dos três instaladores e recusa sobrescrever releases.

## 0.3.1

- Suspende animações e vídeos silenciosos quando a janela fica em segundo plano.
- Restaura somente as mídias e animações que estavam em execução, preservando áudio e chamadas.
- Controla imagens animadas por IPC limitado ao conteúdo confiável do aplicativo.
- Amplia os testes da barra de título e do comportamento em segundo plano.

## 0.3.0

- Primeira distribuição do cliente em repositório público independente, licença MIT.
- Fontes Electron, preload, captura nativa e adaptador de áudio do renderer.
- Lockfile e ferramentas próprios, sem dependência de acesso à plataforma.
- Builds Windows x64, Debian amd64 e macOS Apple Silicon arm64 via GitHub Actions.
- Documentação de permissões, rede, processos, integração e distribuição.
- Mantém o modal Janelas/Telas e a correção de altura da versão 0.2.3.
