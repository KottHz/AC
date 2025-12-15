# Anti-Cheat MVP - Windows Kernel-Mode Driver

Sistema anti-cheat mínimo viável para Windows, composto por um driver kernel-mode e um aplicativo user-mode para monitoramento e detecção de eventos críticos.

## 📋 Estrutura do Projeto

```
AC/
├── driver/              # Driver kernel-mode
│   ├── driver.c        # Código principal do driver
│   ├── driver.h        # Headers do driver
│   ├── driver.def      # Arquivo de definição
│   └── driver.vcxproj  # Projeto Visual Studio
├── usermode/           # Aplicativo user-mode
│   ├── main.c         # Código principal do aplicativo
│   └── usermode.vcxproj # Projeto Visual Studio
├── shared/             # Código compartilhado
│   └── ioctl.h        # Definições de IOCTL e estruturas
├── AntiCheat.sln      # Solução Visual Studio
└── README.md          # Este arquivo
```

## 🔧 Requisitos

### Software Necessário

1. **Visual Studio 2019 ou superior**
   - Download: https://visualstudio.microsoft.com/
   - Componentes necessários:
     - Desktop development with C++
     - Windows 10 SDK (ou superior)

2. **Windows Driver Kit (WDK)**
   - Download: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
   - Versão compatível com sua versão do Visual Studio

3. **Windows 10/11** (para desenvolvimento e teste)

### Hardware

- Processador x64 (recomendado) ou x86
- Mínimo 4GB RAM
- Espaço em disco: ~10GB (para WDK e Visual Studio)

## 🏗️ Instruções de Build

### 1. Preparar o Ambiente

1. Instale o Visual Studio com os componentes mencionados
2. Instale o Windows Driver Kit (WDK)
3. Reinicie o computador após a instalação

### 2. Abrir o Projeto

1. Abra o Visual Studio
2. Abra a solução `AntiCheat.sln`
3. Aguarde o Visual Studio carregar os projetos

### 3. Configurar o Build

1. Selecione a configuração desejada:
   - **Debug** ou **Release**
   - **x64** (recomendado) ou **Win32**

2. Para o driver:
   - Certifique-se de que o projeto `driver` está configurado para usar o WDK
   - O Visual Studio deve detectar automaticamente o WDK instalado

### 4. Compilar

1. **Build da Solução:**
   - Menu: `Build` → `Build Solution` (ou `Ctrl+Shift+B`)
   - Ou clique com botão direito na solução → `Build Solution`

2. **Arquivos gerados:**
   - Driver: `driver\x64\Debug\AntiCheatDriver.sys` (ou Release)
   - User-mode: `usermode\x64\Debug\usermode.exe` (ou Release)

### 5. Verificar Build

- Verifique a janela `Output` no Visual Studio
- Deve mostrar `Build succeeded` sem erros
- Se houver erros, verifique:
  - WDK está instalado corretamente
  - SDK do Windows está instalado
  - Configuração da plataforma (x64/x86) está correta

## 🧪 Instruções de Teste

### ⚠️ IMPORTANTE: Test Mode

Este driver precisa ser executado em **Test Mode** do Windows. **NÃO use em produção sem assinatura digital adequada!**

### 1. Habilitar Test Mode

**Opção A: Via BCDEdit (Recomendado)**

1. Abra o PowerShell ou CMD como **Administrador**
2. Execute:
   ```cmd
   bcdedit /set testsigning on
   ```
3. Reinicie o computador
4. Você verá uma marca d'água "Test Mode" no canto inferior direito da tela

**Opção B: Via Configurações do Windows**

1. Abra `Configurações` → `Atualização e Segurança` → `Recuperação`
2. Clique em `Reiniciar agora` em "Inicialização avançada"
3. Escolha `Solução de problemas` → `Opções avançadas` → `Configurações de inicialização`
4. Reinicie e pressione `F7` para habilitar "Habilitar modo de teste"

### 2. Desabilitar Test Mode (quando não estiver testando)

```cmd
bcdedit /set testsigning off
```
Reinicie o computador.

### 3. Carregar o Driver

**Método A: Usando sc.exe (Recomendado)**

1. Abra o PowerShell ou CMD como **Administrador**
2. Navegue até a pasta onde está o `.sys`:
   ```cmd
   cd C:\Users\Luizr\Music\AC\driver\x64\Debug
   ```
3. Instale o driver:
   ```cmd
   sc create AntiCheatDriver type= kernel binPath= "C:\Users\Luizr\Music\AC\driver\x64\Debug\AntiCheatDriver.sys"
   ```
4. Inicie o driver:
   ```cmd
   sc start AntiCheatDriver
   ```
5. Verifique o status:
   ```cmd
   sc query AntiCheatDriver
   ```

**Método B: Usando OSR Driver Loader (Ferramenta externa)**

1. Baixe o OSR Driver Loader (fonte confiável)
2. Use a ferramenta para carregar o driver

### 4. Executar o Aplicativo User-Mode

1. Abra o PowerShell ou CMD (não precisa ser admin, mas pode ajudar)
2. Navegue até a pasta do executável:
   ```cmd
   cd C:\Users\Luizr\Music\AC\usermode\x64\Debug
   ```
3. Execute:
   ```cmd
   usermode.exe
   ```

### 5. Testar Funcionalidades

1. **Definir PID Alvo:**
   - Escolha opção `1` no menu
   - Digite o PID de um processo (ex: `explorer.exe` - use Task Manager para ver o PID)

2. **Iniciar Sessão:**
   - Escolha opção `2` no menu
   - O driver começará a monitorar o processo

3. **Ver Eventos:**
   - Escolha opção `4` no menu
   - Você verá eventos como:
     - Handles abertos para o processo alvo
     - Threads criadas no processo alvo
     - Novos processos criados
     - Drivers/imagens carregados

4. **Ver Heartbeat:**
   - Escolha opção `5` no menu
   - Mostra o último heartbeat do kernel (deve atualizar a cada 1 segundo)

5. **Parar Sessão:**
   - Escolha opção `3` no menu
   - O driver para de monitorar

### 6. Descarregar o Driver

1. Abra o PowerShell ou CMD como **Administrador**
2. Pare o driver:
   ```cmd
   sc stop AntiCheatDriver
   ```
3. Remova o driver:
   ```cmd
   sc delete AntiCheatDriver
   ```

## 🔍 Funcionalidades Implementadas

### Driver (Kernel-Mode)

✅ **Monitoramento de Handle**
- Usa `ObRegisterCallbacks`
- Detecta quando qualquer processo abre handle para o processo alvo
- Registra PID origem, PID destino e DesiredAccess

✅ **Monitoramento de Thread**
- Usa `PsSetCreateThreadNotifyRoutine`
- Detecta criação de threads no processo alvo

✅ **Monitoramento de Processos**
- Usa `PsSetCreateProcessNotifyRoutine`
- Registra criação de novos processos durante a sessão

✅ **Monitoramento de Drivers/Imagens**
- Usa `PsSetLoadImageNotifyRoutine`
- Registra carregamento de drivers e imagens

✅ **Heartbeat Kernel**
- Envia heartbeat a cada 1 segundo
- Usa DPC e Timer para precisão

✅ **IOCTLs Implementados**
- `IOCTL_SET_TARGET_PID` - Define o PID alvo
- `IOCTL_START_SESSION` - Inicia a sessão de monitoramento
- `IOCTL_STOP_SESSION` - Para a sessão
- `IOCTL_GET_EVENTS` - Obtém eventos coletados
- `IOCTL_GET_HEARTBEAT` - Obtém último heartbeat

### Aplicativo User-Mode

✅ **Interface Console**
- Menu interativo
- Definição de PID alvo
- Controle de sessão (iniciar/parar)
- Visualização de eventos
- Visualização de heartbeat

✅ **Formatação de Eventos**
- Timestamps legíveis
- Informações detalhadas de cada evento
- Nomes de processos e imagens

## ⚠️ Avisos Importantes

1. **Test Mode Obrigatório**
   - Este driver só funciona em Test Mode
   - Não use em produção sem assinatura digital adequada

2. **Privilégios Administrativos**
   - O driver precisa ser carregado como administrador
   - O aplicativo user-mode pode funcionar sem admin, mas alguns eventos podem não ser capturados

3. **Estabilidade**
   - Este é um MVP (Minimum Viable Product)
   - Teste em ambiente controlado
   - Bugs podem causar BSOD (Blue Screen of Death)

4. **Performance**
   - O driver monitora eventos em tempo real
   - Pode haver impacto mínimo de performance
   - O buffer de eventos tem limite de 100 eventos

5. **Segurança**
   - Este código é para fins educacionais e de desenvolvimento
   - Não use em produção sem revisão de segurança adequada

## 🐛 Troubleshooting

### Driver não carrega

- Verifique se o Test Mode está habilitado
- Verifique se você está executando como administrador
- Verifique os logs do Event Viewer (Windows Logs → System)

### Aplicativo não conecta ao driver

- Verifique se o driver está rodando: `sc query AntiCheatDriver`
- Verifique se o nome do dispositivo está correto
- Tente executar o aplicativo como administrador

### BSOD (Blue Screen)

- Descarregue o driver imediatamente
- Verifique os logs do Event Viewer
- Revise o código do driver para possíveis bugs
- Use WinDbg para analisar o dump

### Eventos não aparecem

- Verifique se a sessão está ativa
- Verifique se o PID alvo está correto
- Verifique se há processos interagindo com o alvo
- Use o DebugView para ver logs do kernel (KdPrint)

## 📚 Recursos Adicionais

- [Windows Driver Kit Documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/)
- [Kernel-Mode Driver Architecture](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/)
- [ObRegisterCallbacks](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-obregistercallbacks)
- [Process and Thread Notify Routines](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/process-and-thread-notify-routines)

## 📝 Licença

Este projeto é fornecido "como está" para fins educacionais e de desenvolvimento. Use por sua conta e risco.

## 🔄 Próximos Passos (Futuras Melhorias)

- Assinatura digital para produção
- Comunicação via named pipes ou sockets
- Interface gráfica (GUI) para o user-mode
- Logs em arquivo
- Filtros de eventos mais avançados
- Detecção de técnicas específicas de cheats
- Proteção contra bypass
- Análise comportamental

---

**Desenvolvido como MVP para sistema anti-cheat Windows**

