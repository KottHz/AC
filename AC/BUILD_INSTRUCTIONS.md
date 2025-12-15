# Instruções Detalhadas de Build

## Pré-requisitos

### 1. Visual Studio 2019 ou 2022
- Baixe em: https://visualstudio.microsoft.com/
- Durante a instalação, selecione:
  - **Desktop development with C++**
  - **Windows 10 SDK** (ou superior)
  - **Windows 11 SDK** (opcional, mas recomendado)

### 2. Windows Driver Kit (WDK)
- Baixe em: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
- **IMPORTANTE**: Instale a versão do WDK compatível com sua versão do Visual Studio
- Após instalar, reinicie o computador

### 3. Verificar Instalação
Abra o PowerShell e execute:
```powershell
# Verificar se o WDK está instalado
Test-Path "C:\Program Files (x86)\Windows Kits\10\Include"
```

## Build do Projeto

### Método 1: Visual Studio (Recomendado)

1. **Abrir a Solução**
   - Abra o Visual Studio
   - File → Open → Project/Solution
   - Selecione `AntiCheat.sln`

2. **Configurar Build**
   - No menu superior, selecione:
     - Configuration: **Debug** ou **Release**
     - Platform: **x64** (recomendado) ou **Win32**

3. **Compilar**
   - Menu: `Build` → `Build Solution` (ou `Ctrl+Shift+B`)
   - Aguarde a compilação terminar

4. **Verificar Resultados**
   - Driver: `driver\x64\Debug\AntiCheatDriver.sys`
   - User-mode: `usermode\x64\Debug\usermode.exe`

### Método 2: Linha de Comando (MSBuild)

1. **Abrir Developer Command Prompt**
   - Inicie o menu Iniciar
   - Procure por "Developer Command Prompt for VS"
   - Execute como Administrador

2. **Navegar até o Projeto**
   ```cmd
   cd C:\Users\Luizr\Music\AC
   ```

3. **Compilar**
   ```cmd
   msbuild AntiCheat.sln /p:Configuration=Debug /p:Platform=x64
   ```

## Problemas Comuns de Build

### Erro: "Cannot open include file: 'ntddk.h'"
**Solução:**
- Verifique se o WDK está instalado
- No Visual Studio: Project Properties → Configuration Properties → VC++ Directories
- Adicione o caminho do WDK em "Include Directories"

### Erro: "LINK : fatal error LNK1104: cannot open file 'ntoskrnl.lib'"
**Solução:**
- Verifique se o WDK está instalado
- No Visual Studio: Project Properties → Configuration Properties → Linker → Input
- Adicione o caminho do WDK em "Additional Library Directories"

### Erro: "Platform Toolset not found"
**Solução:**
- Instale o WDK compatível com sua versão do Visual Studio
- No Visual Studio: Project Properties → Configuration Properties → General
- Verifique se "Platform Toolset" está configurado para "WindowsKernelModeDriver10.0"

### Erro: "Driver type not specified"
**Solução:**
- No arquivo `.vcxproj`, verifique se `DriverType` está definido como `KMDF`
- Isso deve estar em: `<DriverType>KMDF</DriverType>`

## Verificação Pós-Build

### Verificar Arquivos Gerados

```cmd
# Verificar se o driver foi compilado
dir driver\x64\Debug\*.sys

# Verificar se o executável foi compilado
dir usermode\x64\Debug\*.exe
```

### Verificar Assinatura (Test Mode)

O driver compilado **não** terá assinatura digital. Isso é normal para desenvolvimento.
Você precisará habilitar o Test Mode do Windows para carregar o driver.

## Próximos Passos

Após compilar com sucesso:
1. Habilite o Test Mode (veja README.md)
2. Carregue o driver (veja README.md)
3. Execute o aplicativo user-mode (veja README.md)

