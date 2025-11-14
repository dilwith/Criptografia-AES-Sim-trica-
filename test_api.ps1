# Teste do Web Service Middleware
# Este é um script PowerShell para testar o middleware

$PORT = 8080
$API_TOKEN = "middleware-token-2024"
$BASE_URL = "http://localhost:$PORT"

# Função para testar se o servidor está rodando
function Test-Server {
    try {
        $response = Invoke-WebRequest -Uri "$BASE_URL/api/clientes/999" -Headers @{"Authorization" = "Bearer $API_TOKEN"} -Method GET -ErrorAction Stop
        return $true
    }
    catch {
        return $false
    }
}

# Função para cadastrar cliente
function Test-CadastroCliente {
    Write-Host "=== Testando Cadastro de Cliente ===" -ForegroundColor Green
    
    $clienteData = @{
        nome = "Maria Silva"
        email = "maria.silva@email.com"
        cpf = "123.456.789-00"
    } | ConvertTo-Json

    try {
        $response = Invoke-WebRequest -Uri "$BASE_URL/api/clientes" `
            -Method POST `
            -Headers @{
                "Authorization" = "Bearer $API_TOKEN"
                "Content-Type" = "application/json"
            } `
            -Body $clienteData

        Write-Host "Status: $($response.StatusCode)" -ForegroundColor Yellow
        Write-Host "Resposta:" -ForegroundColor Yellow
        $response.Content | ConvertFrom-Json | ConvertTo-Json -Depth 10
        
        # Extrair ID do cliente para próximos testes
        $responseObj = $response.Content | ConvertFrom-Json
        return $responseObj.client_id
    }
    catch {
        Write-Host "Erro no cadastro: $($_.Exception.Message)" -ForegroundColor Red
        return $null
    }
}

# Função para consultar cliente
function Test-ConsultaCliente {
    param($clientId)
    
    Write-Host "=== Testando Consulta de Cliente ===" -ForegroundColor Green
    
    try {
        $response = Invoke-WebRequest -Uri "$BASE_URL/api/clientes/$clientId" `
            -Method GET `
            -Headers @{"Authorization" = "Bearer $API_TOKEN"}

        Write-Host "Status: $($response.StatusCode)" -ForegroundColor Yellow
        Write-Host "Resposta:" -ForegroundColor Yellow
        $response.Content | ConvertFrom-Json | ConvertTo-Json -Depth 10
    }
    catch {
        Write-Host "Erro na consulta: $($_.Exception.Message)" -ForegroundColor Red
    }
}

# Função para testar autenticação inválida
function Test-AuthenticationError {
    Write-Host "=== Testando Token Inválido ===" -ForegroundColor Green
    
    try {
        $response = Invoke-WebRequest -Uri "$BASE_URL/api/clientes/1" `
            -Method GET `
            -Headers @{"Authorization" = "Bearer token-invalido"}
    }
    catch {
        $errorResponse = $_.Exception.Response
        $stream = $errorResponse.GetResponseStream()
        $reader = New-Object System.IO.StreamReader($stream)
        $responseBody = $reader.ReadToEnd()
        
        Write-Host "Status: $($errorResponse.StatusCode)" -ForegroundColor Yellow
        Write-Host "Resposta:" -ForegroundColor Yellow
        Write-Host $responseBody
    }
}

# Script principal
Write-Host "=== Script de Teste do Web Service Middleware ===" -ForegroundColor Cyan
Write-Host ""

# Verificar se o servidor está rodando
Write-Host "Verificando se o servidor está rodando..." -ForegroundColor White
if (-not (Test-Server)) {
    Write-Host "ERRO: Servidor não está rodando!" -ForegroundColor Red
    Write-Host "Para iniciar o servidor, execute:" -ForegroundColor Yellow
    Write-Host "  .\bin\middleware_simple.exe" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Ou se tiver as dependências instaladas:" -ForegroundColor Yellow
    Write-Host "  make run" -ForegroundColor Yellow
    exit 1
}

Write-Host "Servidor está rodando! ✓" -ForegroundColor Green
Write-Host ""

# Executar testes
$clientId = Test-CadastroCliente
Write-Host ""

if ($clientId) {
    Test-ConsultaCliente -clientId $clientId
    Write-Host ""
}

Test-AuthenticationError
Write-Host ""

Write-Host "=== Testes Concluídos ===" -ForegroundColor Cyan