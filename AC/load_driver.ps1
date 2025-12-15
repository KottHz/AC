# Script para carregar o driver AntiCheat
# Execute como Administrador

Write-Host "=== Carregando Driver AntiCheat ===" -ForegroundColor Cyan

# Parar o serviço se estiver rodando
Write-Host "`n[1/5] Parando serviço (se existir)..." -ForegroundColor Yellow
$service = Get-Service -Name "AntiCheatDriver" -ErrorAction SilentlyContinue
if ($service) {
    if ($service.Status -eq "Running") {
        Stop-Service -Name "AntiCheatDriver" -Force -ErrorAction SilentlyContinue
        Start-Sleep -Seconds 2
    }
    Remove-Service -Name "AntiCheatDriver" -ErrorAction SilentlyContinue
    Write-Host "   Serviço removido." -ForegroundColor Green
} else {
    Write-Host "   Serviço não existe." -ForegroundColor Gray
}

# Verificar se o arquivo existe
$driverPath = "C:\Users\Luizr\Music\AC\driver\x64\Debug\AntiCheatDriver.sys"
if (-not (Test-Path $driverPath)) {
    # Tentar nome alternativo
    $driverPath = "C:\Users\Luizr\Music\AC\driver\x64\Debug\driver.sys"
    if (-not (Test-Path $driverPath)) {
        Write-Host "`nERRO: Arquivo do driver não encontrado!" -ForegroundColor Red
        Write-Host "   Procurando em: C:\Users\Luizr\Music\AC\driver\x64\Debug\" -ForegroundColor Yellow
        exit 1
    }
}

Write-Host "`n[2/5] Arquivo do driver encontrado: $driverPath" -ForegroundColor Green

# Criar o serviço
Write-Host "`n[3/5] Criando serviço..." -ForegroundColor Yellow
$result = sc.exe create AntiCheatDriver type= kernel binPath= "$driverPath"
if ($LASTEXITCODE -ne 0) {
    Write-Host "   ERRO ao criar serviço!" -ForegroundColor Red
    Write-Host "   Saída: $result" -ForegroundColor Red
    exit 1
}
Write-Host "   Serviço criado com sucesso." -ForegroundColor Green

# Aguardar um pouco
Start-Sleep -Seconds 1

# Iniciar o serviço
Write-Host "`n[4/5] Iniciando serviço..." -ForegroundColor Yellow
$result = sc.exe start AntiCheatDriver
if ($LASTEXITCODE -ne 0) {
    Write-Host "   ERRO ao iniciar serviço!" -ForegroundColor Red
    Write-Host "   Saída: $result" -ForegroundColor Red
    Write-Host "`n   Verificando status..." -ForegroundColor Yellow
    sc.exe query AntiCheatDriver
    exit 1
}

# Aguardar um pouco
Start-Sleep -Seconds 1

# Verificar status
Write-Host "`n[5/5] Verificando status..." -ForegroundColor Yellow
$status = sc.exe query AntiCheatDriver
Write-Host $status

$service = Get-Service -Name "AntiCheatDriver" -ErrorAction SilentlyContinue
if ($service -and $service.Status -eq "Running") {
    Write-Host "`n=== Driver carregado com SUCESSO! ===" -ForegroundColor Green
    Write-Host "   Você pode agora executar o aplicativo user-mode." -ForegroundColor Cyan
} else {
    Write-Host "`n=== Driver NÃO está rodando ===" -ForegroundColor Red
    Write-Host "   Verifique o Event Viewer para mais detalhes." -ForegroundColor Yellow
}

