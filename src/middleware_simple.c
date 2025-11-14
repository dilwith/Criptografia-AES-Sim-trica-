#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#define PORT 8080
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 1000

// Estruturas
typedef struct {
    int id;
    char nome[256];
    char email[256];
    char cpf[32];
} Cliente;

typedef struct {
    Cliente clients[MAX_CLIENTS];
    int client_count;
    int next_id;
} Database;

// Banco de dados global
Database db = {0};

// Protótipos
void init_server();
void cleanup_server();
void handle_client(int client_socket);
void send_response(int client_socket, int status, const char* content_type, const char* content);
int authenticate_request(const char* headers);
void handle_post_clientes(int client_socket, const char* body);
void handle_get_cliente(int client_socket, int client_id);
char* extract_json_field(const char* json, const char* field);

int main() {
    printf("=== Web Service Middleware com Criptografia (Versão Simples) ===\n");
    printf("Iniciando servidor na porta %d...\n", PORT);

    // Inicializar banco de dados
    db.client_count = 0;
    db.next_id = 1;

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        printf("Erro ao inicializar Winsock\n");
        return 1;
    }
#endif

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        printf("Erro ao criar socket\n");
        return 1;
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        printf("Erro ao fazer bind do socket\n");
        return 1;
    }

    if (listen(server_socket, 5) == -1) {
        printf("Erro ao colocar socket em modo de escuta\n");
        return 1;
    }

    printf("Servidor iniciado com sucesso!\n");
    printf("Endpoints disponíveis:\n");
    printf("  POST http://localhost:%d/api/clientes - Cadastrar cliente\n", PORT);
    printf("  GET  http://localhost:%d/api/clientes/{id} - Consultar cliente\n", PORT);
    printf("\nToken de autenticação: middleware-token-2024\n");
    printf("\nPressione Ctrl+C para parar o servidor...\n");

    while (1) {
        struct sockaddr_in client_addr;
        int addr_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);
        
        if (client_socket == -1) {
            printf("Erro ao aceitar conexão\n");
            continue;
        }

        printf("Cliente conectado\n");
        handle_client(client_socket);
        
#ifdef _WIN32
        closesocket(client_socket);
#else
        close(client_socket);
#endif
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif

    return 0;
}

void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    int bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    
    if (bytes_received <= 0) {
        return;
    }
    
    buffer[bytes_received] = '\0';
    printf("Requisição recebida:\n%s\n", buffer);

    // Parser HTTP simples
    char method[16], path[256], version[16];
    sscanf(buffer, "%s %s %s", method, path, version);

    // Verificar autenticação
    if (!authenticate_request(buffer)) {
        send_response(client_socket, 401, "application/json", 
                     "{\"error\": \"Unauthorized - Token inválido\"}");
        return;
    }

    // Roteamento
    if (strcmp(method, "POST") == 0 && strcmp(path, "/api/clientes") == 0) {
        char* body = strstr(buffer, "\r\n\r\n");
        if (body) {
            body += 4; // Pular "\r\n\r\n"
            handle_post_clientes(client_socket, body);
        } else {
            send_response(client_socket, 400, "application/json", 
                         "{\"error\": \"Dados JSON obrigatórios\"}");
        }
    }
    else if (strcmp(method, "GET") == 0 && strncmp(path, "/api/clientes/", 14) == 0) {
        int client_id = atoi(path + 14);
        handle_get_cliente(client_socket, client_id);
    }
    else {
        send_response(client_socket, 404, "application/json", 
                     "{\"error\": \"Endpoint não encontrado\"}");
    }
}

int authenticate_request(const char* headers) {
    char* auth_header = strstr(headers, "Authorization: Bearer ");
    if (!auth_header) {
        printf("Header Authorization não encontrado\n");
        return 0;
    }
    
    auth_header += 22; // Pular "Authorization: Bearer "
    if (strncmp(auth_header, "middleware-token-2024", 21) == 0) {
        return 1;
    }
    
    printf("Token inválido\n");
    return 0;
}

void handle_post_clientes(int client_socket, const char* body) {
    printf("POST /api/clientes\n");
    printf("Body: %s\n", body);

    // Extrair dados do JSON (parser simples)
    char* nome = extract_json_field(body, "nome");
    char* email = extract_json_field(body, "email");
    char* cpf = extract_json_field(body, "cpf");

    if (!nome || !email || !cpf) {
        send_response(client_socket, 400, "application/json",
                     "{\"error\": \"Campos obrigatórios: nome, email, cpf\"}");
        if (nome) free(nome);
        if (email) free(email);
        if (cpf) free(cpf);
        return;
    }

    // Salvar no banco simulado
    if (db.client_count >= MAX_CLIENTS) {
        send_response(client_socket, 500, "application/json",
                     "{\"error\": \"Banco de dados cheio\"}");
        free(nome); free(email); free(cpf);
        return;
    }

    Cliente* new_client = &db.clients[db.client_count];
    new_client->id = db.next_id++;
    strncpy(new_client->nome, nome, sizeof(new_client->nome) - 1);
    strncpy(new_client->email, email, sizeof(new_client->email) - 1);
    strncpy(new_client->cpf, cpf, sizeof(new_client->cpf) - 1);
    db.client_count++;

    // Simular processamento XML e criptografia
    printf("Simulando processamento XML...\n");
    printf("Cliente salvo: ID=%d, Nome=%s, Email=%s\n", new_client->id, new_client->nome, new_client->email);

    // Resposta JSON
    char response[1024];
    snprintf(response, sizeof(response),
        "{"
        "\"success\": true,"
        "\"message\": \"Cliente cadastrado com sucesso\","
        "\"client_id\": %d,"
        "\"timestamp\": %ld"
        "}",
        new_client->id, time(NULL)
    );

    send_response(client_socket, 201, "application/json", response);

    free(nome); free(email); free(cpf);
}

void handle_get_cliente(int client_socket, int client_id) {
    printf("GET /api/clientes/%d\n", client_id);

    // Buscar cliente
    Cliente* found_client = NULL;
    for (int i = 0; i < db.client_count; i++) {
        if (db.clients[i].id == client_id) {
            found_client = &db.clients[i];
            break;
        }
    }

    if (!found_client) {
        char response[256];
        snprintf(response, sizeof(response),
            "{"
            "\"success\": false,"
            "\"message\": \"Cliente não encontrado\","
            "\"client_id\": %d"
            "}",
            client_id
        );
        send_response(client_socket, 404, "application/json", response);
        return;
    }

    // Simular descriptografia do CPF
    printf("Simulando descriptografia...\n");

    char response[1024];
    snprintf(response, sizeof(response),
        "{"
        "\"success\": true,"
        "\"client\": {"
        "\"id\": %d,"
        "\"nome\": \"%s\","
        "\"email\": \"%s\","
        "\"cpf\": \"***.***.***-**\""
        "},"
        "\"timestamp\": %ld"
        "}",
        found_client->id, found_client->nome, found_client->email, time(NULL)
    );

    send_response(client_socket, 200, "application/json", response);
}

void send_response(int client_socket, int status, const char* content_type, const char* content) {
    char response[BUFFER_SIZE];
    char* status_text;

    switch(status) {
        case 200: status_text = "OK"; break;
        case 201: status_text = "Created"; break;
        case 400: status_text = "Bad Request"; break;
        case 401: status_text = "Unauthorized"; break;
        case 404: status_text = "Not Found"; break;
        case 500: status_text = "Internal Server Error"; break;
        default: status_text = "Unknown"; break;
    }

    snprintf(response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, status_text, content_type, strlen(content), content
    );

    send(client_socket, response, strlen(response), 0);
    printf("Resposta enviada: %d %s\n", status, status_text);
}

char* extract_json_field(const char* json, const char* field) {
    char search_pattern[128];
    snprintf(search_pattern, sizeof(search_pattern), "\"%s\":", field);
    
    char* field_start = strstr(json, search_pattern);
    if (!field_start) {
        return NULL;
    }
    
    field_start += strlen(search_pattern);
    
    // Pular espaços e aspas
    while (*field_start && (*field_start == ' ' || *field_start == '"')) {
        field_start++;
    }
    
    char* field_end = field_start;
    while (*field_end && *field_end != '"' && *field_end != ',' && *field_end != '}') {
        field_end++;
    }
    
    int field_length = field_end - field_start;
    char* result = malloc(field_length + 1);
    if (result) {
        strncpy(result, field_start, field_length);
        result[field_length] = '\0';
    }
    
    return result;
}