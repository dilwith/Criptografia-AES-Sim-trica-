# Coleção do Postman para Teste do Middleware

## Configuração
- **Base URL**: `http://localhost:8080`
- **Token**: `middleware-token-2024`

## 1. Cadastro de Cliente - Sucesso

**POST** `/api/clientes`

**Headers:**
```
Content-Type: application/json
Authorization: Bearer middleware-token-2024
```

**Body (JSON):**
```json
{
  "nome": "Ana Costa",
  "email": "ana.costa@empresa.com",
  "cpf": "111.222.333-44"
}
```

**Resposta Esperada (201 Created):**
```json
{
  "success": true,
  "message": "Cliente cadastrado com sucesso",
  "client_id": 1,
  "timestamp": 1699123456
}
```

---

## 2. Consulta de Cliente - Sucesso

**GET** `/api/clientes/1`

**Headers:**
```
Authorization: Bearer middleware-token-2024
```

**Resposta Esperada (200 OK):**
```json
{
  "success": true,
  "client": {
    "id": 1,
    "nome": "Ana Costa",
    "email": "ana.costa@empresa.com",
    "cpf": "***.***.***-**"
  },
  "timestamp": 1699123456
}
```

---

## 3. Erro de Autenticação

**GET** `/api/clientes/1`

**Headers:**
```
Authorization: Bearer token-invalido
```

**Resposta Esperada (401 Unauthorized):**
```json
{
  "error": "Unauthorized - Token inválido"
}
```

---

## 4. Cliente Não Encontrado

**GET** `/api/clientes/999`

**Headers:**
```
Authorization: Bearer middleware-token-2024
```

**Resposta Esperada (404 Not Found):**
```json
{
  "success": false,
  "message": "Cliente não encontrado",
  "client_id": 999
}
```

---

## 5. Dados Inválidos no Cadastro

**POST** `/api/clientes`

**Headers:**
```
Content-Type: application/json
Authorization: Bearer middleware-token-2024
```

**Body (JSON) - Campos faltando:**
```json
{
  "nome": "João Silva"
}
```

**Resposta Esperada (400 Bad Request):**
```json
{
  "error": "Campos obrigatórios: nome, email, cpf"
}
```

---

## 6. Endpoint Inexistente

**GET** `/api/inexistente`

**Headers:**
```
Authorization: Bearer middleware-token-2024
```

**Resposta Esperada (404 Not Found):**
```json
{
  "error": "Endpoint não encontrado"
}
```

---

## Script de Exemplo (Bash/Curl)

```bash
#!/bin/bash

API_BASE="http://localhost:8080"
TOKEN="middleware-token-2024"

echo "=== Testando Web Service Middleware ==="

# Teste 1: Cadastrar cliente
echo "1. Cadastrando cliente..."
RESPONSE=$(curl -s -X POST "$API_BASE/api/clientes" \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer $TOKEN" \
  -d '{"nome": "Pedro Santos", "email": "pedro@email.com", "cpf": "555.666.777-88"}')
echo "Resposta: $RESPONSE"

# Extrair ID (simplificado)
CLIENT_ID=$(echo $RESPONSE | grep -o '"client_id":[0-9]*' | cut -d':' -f2)
echo "ID do cliente: $CLIENT_ID"

echo ""

# Teste 2: Consultar cliente
echo "2. Consultando cliente..."
curl -s -X GET "$API_BASE/api/clientes/$CLIENT_ID" \
  -H "Authorization: Bearer $TOKEN" | jq '.'

echo ""

# Teste 3: Erro de autenticação
echo "3. Testando token inválido..."
curl -s -X GET "$API_BASE/api/clientes/1" \
  -H "Authorization: Bearer token-invalido" | jq '.'

echo ""
echo "=== Testes concluídos ==="
```