# Guia de Instalação e Teste

## Opções para Compilar o Projeto

### Opção 1: Instalar MinGW-w64 (Recomendado)

1. **Baixe e instale MSYS2:**
   - Acesse: https://www.msys2.org/
   - Baixe o instalador e execute
   - Siga as instruções de instalação

2. **Configure o MSYS2:**
   ```bash
   # Atualizar o sistema
   pacman -Syu
   
   # Instalar GCC e ferramentas
   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make
   
   # Instalar bibliotecas (para versão completa)
   pacman -S mingw-w64-x86_64-libmicrohttpd mingw-w64-x86_64-json-c mingw-w64-x86_64-openssl
   ```

3. **Adicionar ao PATH:**
   - Adicione `C:\msys64\mingw64\bin` ao PATH do Windows

### Opção 2: Visual Studio (Windows)

1. **Instalar Visual Studio Community:**
   - Baixe: https://visualstudio.microsoft.com/vs/community/
   - Selecione "Desenvolvimento para desktop com C++"

2. **Compilar pelo Developer Command Prompt:**
   ```cmd
   cl src\middleware_simple.c /Fe:middleware_simple.exe ws2_32.lib
   ```

### Opção 3: Chocolatey

1. **Instalar Chocolatey:**
   ```powershell
   Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
   ```

2. **Instalar MinGW:**
   ```powershell
   choco install mingw
   ```

## Como Compilar e Executar

### Versão Simples (sem dependências externas)

```powershell
# 1. Compilar
gcc -o bin/middleware_simple.exe src/middleware_simple.c -lws2_32

# 2. Executar
./bin/middleware_simple.exe
```

### Versão Completa (com bibliotecas)

```powershell
# 1. Compilar
make all

# 2. Executar
make run
```

## Como Testar

### Método 1: Script PowerShell Automatizado

```powershell
# Executar o servidor (em um terminal)
./bin/middleware_simple.exe

# Em outro terminal, executar os testes
./test_api.ps1
```

### Método 2: Curl (se instalado)

```bash
# Cadastrar cliente
curl -X POST http://localhost:8080/api/clientes \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer middleware-token-2024" \
  -d '{"nome": "João Silva", "email": "joao@email.com", "cpf": "123.456.789-00"}'

# Consultar cliente (substitua 1 pelo ID retornado)
curl -X GET http://localhost:8080/api/clientes/1 \
  -H "Authorization: Bearer middleware-token-2024"
```

### Método 3: Postman/Insomnia

1. **Cadastrar Cliente (POST):**
   - URL: `http://localhost:8080/api/clientes`
   - Method: POST
   - Headers:
     - `Content-Type: application/json`
     - `Authorization: Bearer middleware-token-2024`
   - Body (JSON):
     ```json
     {
       "nome": "Maria Santos",
       "email": "maria.santos@email.com", 
       "cpf": "987.654.321-00"
     }
     ```

2. **Consultar Cliente (GET):**
   - URL: `http://localhost:8080/api/clientes/{id}`
   - Method: GET
   - Headers:
     - `Authorization: Bearer middleware-token-2024`

## Troubleshooting

### Erro: "gcc não é reconhecido"
- Instale MinGW-w64 ou Visual Studio
- Adicione ao PATH do Windows

### Erro: "bind: Address already in use"
- A porta 8080 já está em uso
- Termine outros processos ou mude a porta no código

### Erro: "WSAStartup failed"
- Problema com Windows Sockets
- Reinicie o terminal como administrador

### Erro: Bibliotecas não encontradas
- Use a versão simples (`middleware_simple.c`) 
- Ou instale as bibliotecas com MSYS2

## Estrutura dos Testes

O script de teste (`test_api.ps1`) executa:

1. ✅ Verifica se o servidor está rodando
2. ✅ Testa cadastro de cliente (POST)
3. ✅ Testa consulta de cliente (GET)
4. ✅ Testa autenticação inválida (401)
5. ✅ Exibe respostas JSON formatadas

## Logs do Servidor

O servidor exibe:
- Requisições recebidas
- Dados processados
- Clientes cadastrados
- Estatísticas do banco simulado