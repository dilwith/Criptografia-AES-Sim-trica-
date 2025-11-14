# Web Service Middleware com Criptografia AES

## Descrição do Projeto

Este projeto implementa um **Web Service Middleware** que atua como intermediário entre clientes externos e um sistema legado, utilizando criptografia AES-256-CBC para garantir a confidencialidade dos dados sensíveis em trânsito.

## Arquitetura do Sistema

```
Cliente Externo → Middleware REST → Sistema Legado
    (JSON)           (XML + AES)        (XML)
```

### Componentes Principais

1. **Cliente Externo**: Aplicações web/mobile que enviam requisições JSON
2. **Middleware REST**: API desenvolvida em C que converte JSON→XML e aplica criptografia
3. **Sistema Legado Simulado**: Módulo que processa XML e mantém dados em memória

## Tecnologias Utilizadas

- **Linguagem**: C (padrão C99)
- **Servidor HTTP**: libmicrohttpd
- **Processamento JSON**: json-c
- **Criptografia**: OpenSSL (AES-256-CBC)
- **Build System**: GNU Make
- **Plataforma**: Cross-platform (Linux/Windows/macOS)

## Funcionalidades Implementadas

### Endpoints da API

#### POST /api/clientes
**Objetivo**: Cadastrar um novo cliente

**Entrada** (JSON):
```json
{
  "nome": "João Silva",
  "email": "joao.silva@email.com",
  "cpf": "123.456.789-00"
}
```

**Processamento**:
1. Validação dos dados de entrada
2. Conversão JSON → XML
3. Criptografia do CPF usando AES-256-CBC
4. Envio do XML criptografado para o sistema legado
5. Processamento da resposta

**Saída** (JSON):
```json
{
  "success": true,
  "message": "Cliente cadastrado com sucesso",
  "client_id": 1001,
  "timestamp": 1699123456
}
```

#### GET /api/clientes/{id}
**Objetivo**: Consultar dados de um cliente

**Processamento**:
1. Validação do ID fornecido
2. Geração de XML de consulta
3. Envio para o sistema legado
4. Descriptografia dos dados sensíveis
5. Conversão XML → JSON

**Saída** (JSON):
```json
{
  "success": true,
  "client": {
    "id": 1001,
    "nome": "João Silva", 
    "email": "joao.silva@email.com",
    "cpf": "***.***.***-**"
  },
  "timestamp": 1699123456
}
```

## Configuração de Segurança

### Criptografia
- **Algoritmo**: AES-256-CBC
- **Tamanho da Chave**: 256 bits (32 bytes)
- **IV**: Gerado aleatoriamente para cada operação
- **Dados Criptografados**: CPF do cliente
- **Codificação**: Base64 para transporte no XML

### Autenticação
- **Método**: Bearer Token
- **Header**: `Authorization: Bearer middleware-token-2024`
- **Validação**: Verificação do token em todas as requisições

### Estrutura XML

#### Requisição de Cadastro
```xml
<?xml version="1.0" encoding="UTF-8"?>
<LegacyRequest>
  <Operation>CREATE_CLIENT</Operation>
  <Timestamp>1699123456</Timestamp>
  <Client>
    <Nome>João Silva</Nome>
    <Email>joao.silva@email.com</Email>
    <CPF>
      <EncryptedData>U2FsdGVkX1+abc123def456...</EncryptedData>
      <IV>1234567890abcdef1234567890abcdef</IV>
      <Algorithm>AES-256-CBC</Algorithm>
    </CPF>
  </Client>
</LegacyRequest>
```

#### Resposta do Sistema Legado
```xml
<?xml version="1.0" encoding="UTF-8"?>
<LegacyResponse>
  <Status>SUCCESS</Status>
  <Timestamp>1699123456</Timestamp>
  <Operation>CLIENT_CREATED</Operation>
  <Result>
    <ClientID>1001</ClientID>
    <Message>Cliente cadastrado com sucesso no sistema legado</Message>
    <ProcessedBy>LegacySystem v1.0</ProcessedBy>
  </Result>
</LegacyResponse>
```

## Instalação e Execução

### Pré-requisitos

#### Linux (Ubuntu/Debian)
```bash
sudo apt-get update
sudo apt-get install -y build-essential libmicrohttpd-dev libjson-c-dev libssl-dev
```

#### Windows (MSYS2/MinGW)
```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make
pacman -S mingw-w64-x86_64-libmicrohttpd mingw-w64-x86_64-json-c mingw-w64-x86_64-openssl
```

#### macOS (Homebrew)
```bash
brew install libmicrohttpd json-c openssl
```

### Compilação

```bash
# Clonar/baixar o projeto
cd criptografia-AES

# Compilar o projeto
make all

# Ou usar comando de instalação de dependências e compilação
make install-deps  # Linux
make install-deps-windows  # Windows/MSYS2
```

### Execução

```bash
# Executar o middleware
make run

# Ou executar diretamente
./bin/middleware
```

O servidor será iniciado na porta **8080** e ficará aguardando requisições.

## Exemplos de Uso

### 1. Cadastrar Cliente (usando curl)

```bash
curl -X POST http://localhost:8080/api/clientes \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer middleware-token-2024" \
  -d '{
    "nome": "Maria Santos",
    "email": "maria.santos@email.com", 
    "cpf": "987.654.321-00"
  }'
```

**Resposta**:
```json
{
  "success": true,
  "message": "Cliente cadastrado com sucesso",
  "client_id": 1,
  "timestamp": 1699123456
}
```

### 2. Consultar Cliente

```bash
curl -X GET http://localhost:8080/api/clientes/1 \
  -H "Authorization: Bearer middleware-token-2024"
```

**Resposta**:
```json
{
  "success": true,
  "client": {
    "id": 1,
    "nome": "Maria Santos",
    "email": "maria.santos@email.com",
    "cpf": "***.***.***-**"
  },
  "timestamp": 1699123456
}
```

### 3. Teste de Autenticação (Token Inválido)

```bash
curl -X GET http://localhost:8080/api/clientes/1 \
  -H "Authorization: Bearer token-invalido"
```

**Resposta** (401 Unauthorized):
```json
{
  "error": "Unauthorized - Token inválido"
}
```

## Estrutura do Projeto

```
criptografia-AES/
├── Makefile              # Configuração de build
├── README.md             # Este arquivo
├── include/              # Headers (.h)
│   ├── middleware.h      # Definições principais
│   ├── crypto.h          # Funções de criptografia
│   ├── xml_processor.h   # Processamento XML
│   └── legacy_system.h   # Sistema legado
├── src/                  # Código fonte (.c)
│   ├── middleware.c      # Servidor HTTP principal
│   ├── crypto.c          # Implementação AES
│   ├── xml_processor.c   # Conversores XML
│   └── legacy_system.c   # Sistema legado simulado
├── examples/             # Exemplos de uso
│   ├── cadastro.json     # JSON de cadastro
│   ├── cadastro.xml      # XML de requisição
│   └── resposta.xml      # XML de resposta
├── obj/                  # Arquivos objeto (gerados)
└── bin/                  # Executável (gerado)
```

## Comandos Make Disponíveis

```bash
make all          # Compila o projeto
make clean        # Remove arquivos temporários
make run          # Executa o middleware
make debug        # Compila com símbolos de debug
make help         # Exibe ajuda
```

## Logs de Debug

Para habilitar logs detalhados, compile com a flag DEBUG:

```bash
make debug
```

Os logs incluem:
- Detalhes da criptografia/descriptografia
- Conteúdo das requisições XML
- Informações de autenticação
- Estatísticas do sistema legado

## Considerações de Segurança

### Implementação Atual (Exercício)
- **Chave fixa** hardcoded no código (para simplicidade)
- **Token de API simples** para autenticação básica
- **HTTP simples** (não HTTPS)

### Para Ambiente de Produção
- **Gerenciamento seguro de chaves** (HSM, Key Vault)
- **Rotação periódica de chaves**
- **HTTPS obrigatório** com certificados válidos
- **Autenticação robusta** (JWT, OAuth2)
- **Rate limiting** e proteção DDoS
- **Logs de auditoria** detalhados
- **Validação rigorosa de entrada**

## Tratamento de Erros

O sistema implementa tratamento para:
- **400 Bad Request**: JSON inválido, campos obrigatórios ausentes
- **401 Unauthorized**: Token de autenticação inválido
- **404 Not Found**: Cliente não encontrado, endpoint inexistente
- **500 Internal Server Error**: Falhas na criptografia, sistema legado

## Limitações Conhecidas

1. **Parsing XML simplificado** - Usa string matching ao invés de parser XML completo
2. **Banco simulado em memória** - Dados são perdidos ao reiniciar
3. **Thread safety limitado** - Adequado para testes, não para alta concorrência
4. **Validação básica** - CPF e email não são validados estruturalmente

## Possíveis Extensões

- Integração com banco de dados real (PostgreSQL, MySQL)
- Parser XML robusto usando libxml2
- Pool de threads para melhor performance
- Interface web para testes
- Docker containerização
- Logs estruturados (JSON)
- Métricas e monitoramento
- Testes automatizados

## Autor

Desenvolvido como exercício acadêmico de **Criptografia e Web Services**.

## Licença

Este projeto é destinado exclusivamente para fins educacionais.