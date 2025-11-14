#ifndef MIDDLEWARE_H
#define MIDDLEWARE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>
#include <json-c/json.h>

// Configurações do servidor
#define PORT 8080
#define MAX_BUFFER_SIZE 4096
#define API_TOKEN "middleware-token-2024"

// Códigos de resposta HTTP
#define HTTP_OK 200
#define HTTP_CREATED 201
#define HTTP_BAD_REQUEST 400
#define HTTP_UNAUTHORIZED 401
#define HTTP_NOT_FOUND 404
#define HTTP_INTERNAL_ERROR 500

// Estrutura para dados do cliente
typedef struct {
    int id;
    char nome[256];
    char email[256];
    char cpf[32];
} Cliente;

// Estrutura para resposta da API
typedef struct {
    int status;
    char message[512];
    int client_id;
} ApiResponse;

// Protótipos das funções principais
int start_server(void);
int answer_to_connection(void *cls, struct MHD_Connection *connection,
                        const char *url, const char *method,
                        const char *version, const char *upload_data,
                        size_t *upload_data_size, void **con_cls);

// Funções de manipulação de requisições
int handle_post_cliente(struct MHD_Connection *connection, const char *upload_data);
int handle_get_cliente(struct MHD_Connection *connection, const char *client_id);

// Funções utilitárias
int validate_authentication(struct MHD_Connection *connection);
int send_response(struct MHD_Connection *connection, int status_code, 
                 const char *content_type, const char *content);

#endif // MIDDLEWARE_H