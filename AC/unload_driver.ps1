# Script para descarregar o driver AntiCheat
# Execute como Administrador

Write-Host "=== Descarregando Driver AntiCheat ===" -ForegroundColor Cyan

# Parar o serviço
Write-Host "`n[1/2] Parando serviço..." -ForegroundColor Yellow
$service = Get-Service -Name "AntiCheatDriver" -ErrorAction SilentlyContinue
if ($service) {
    if ($service.Status -eq "Running") {
        Stop-Service -Name "AntiCheatDriver" -Force -ErrorAction SilentlyContinue
        Start-Sleep -Seconds 2
        Write-Host "   Serviço parado." -ForegroundColor Green
    } else {
        Write-Host "   Serviço já estava parado." -ForegroundColor Gray
    }
    
    # Remover o serviço
    Write-Host "`n[2/2] Removendo serviço..." -ForegroundColor Yellow
    Remove-Service -Name "AntiCheatDriver" -ErrorAction SilentlyContinue
    Write-Host "   Serviço removido." -ForegroundColor Green
    Write-Host "`n=== Driver descarregado com sucesso! ===" -ForegroundColor Green
} else {
    Write-Host "   Serviço não existe." -ForegroundColor Gray
}

