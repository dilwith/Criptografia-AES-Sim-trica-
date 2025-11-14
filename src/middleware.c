#include "middleware.h"
#include "crypto.h"
#include "xml_processor.h"
#include "legacy_system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>
#include <json-c/json.h>

// Estrutura para dados da requisição
struct connection_info_struct {
    int connection_type;
    char *answer_string;
    struct MHD_PostProcessor *postprocessor;
    char post_data[MAX_BUFFER_SIZE];
    int post_data_size;
};

// Tipos de conexão
#define GET 0
#define POST 1

/**
 * Função principal para iniciar o servidor
 */
int start_server(void) {
    struct MHD_Daemon *daemon;

    printf("=== Web Service Middleware com Criptografia AES ===\n");
    printf("Inicializando servidor na porta %d...\n", PORT);

    // Inicializar sistemas
    if (!crypto_init()) {
        printf("Erro: Falha ao inicializar sistema de criptografia\n");
        return 0;
    }

    if (!legacy_system_init()) {
        printf("Erro: Falha ao inicializar sistema legado\n");
        crypto_cleanup();
        return 0;
    }

    // Inicializar servidor HTTP
    daemon = MHD_start_daemon(
        MHD_USE_SELECT_INTERNALLY,  // Modo de thread
        PORT,                       // Porta
        NULL, NULL,                // Callback de acesso (não usado)
        &answer_to_connection,     // Callback principal
        NULL,                      // Dados extras
        MHD_OPTION_END
    );

    if (NULL == daemon) {
        printf("Erro: Falha ao inicializar servidor HTTP\n");
        legacy_system_cleanup();
        crypto_cleanup();
        return 0;
    }

    printf("Servidor iniciado com sucesso!\n");
    printf("Endpoints disponíveis:\n");
    printf("  POST http://localhost:%d/api/clientes - Cadastrar cliente\n", PORT);
    printf("  GET  http://localhost:%d/api/clientes/{id} - Consultar cliente\n", PORT);
    printf("\nAutenticação: Header 'Authorization: Bearer %s'\n", API_TOKEN);
    printf("\nPressione ENTER para parar o servidor...\n");

    getchar(); // Aguardar entrada do usuário

    printf("\nParando servidor...\n");
    MHD_stop_daemon(daemon);
    
    legacy_system_cleanup();
    crypto_cleanup();

    printf("Servidor finalizado.\n");
    return 1;
}

/**
 * Callback principal para processar requisições HTTP
 */
int answer_to_connection(void *cls, struct MHD_Connection *connection,
                        const char *url, const char *method,
                        const char *version, const char *upload_data,
                        size_t *upload_data_size, void **con_cls) {
    
    struct connection_info_struct *con_info;

    // Primeira chamada para esta conexão
    if (NULL == *con_cls) {
        con_info = malloc(sizeof(struct connection_info_struct));
        if (NULL == con_info) {
            return MHD_NO;
        }

        con_info->answer_string = NULL;
        con_info->postprocessor = NULL;
        memset(con_info->post_data, 0, MAX_BUFFER_SIZE);
        con_info->post_data_size = 0;

        if (0 == strcmp(method, "POST")) {
            con_info->connection_type = POST;
        } else {
            con_info->connection_type = GET;
        }

        *con_cls = (void *)con_info;
        return MHD_YES;
    }

    con_info = *con_cls;

    // Processar dados de upload (POST)
    if (0 == strcmp(method, "POST")) {
        if (*upload_data_size != 0) {
            // Copiar dados recebidos
            int copy_size = *upload_data_size;
            if (con_info->post_data_size + copy_size >= MAX_BUFFER_SIZE) {
                copy_size = MAX_BUFFER_SIZE - con_info->post_data_size - 1;
            }

            if (copy_size > 0) {
                memcpy(con_info->post_data + con_info->post_data_size, upload_data, copy_size);
                con_info->post_data_size += copy_size;
                con_info->post_data[con_info->post_data_size] = '\0';
            }

            *upload_data_size = 0;
            return MHD_YES;
        }
    }

#ifdef DEBUG
    printf("[HTTP] %s %s\n", method, url);
    if (con_info->connection_type == POST && con_info->post_data_size > 0) {
        printf("[HTTP] Dados POST: %s\n", con_info->post_data);
    }
#endif

    // Verificar autenticação
    if (!validate_authentication(connection)) {
        return send_response(connection, HTTP_UNAUTHORIZED, "application/json", 
                           "{\"error\": \"Unauthorized - Token inválido\"}");
    }

    // Roteamento de endpoints
    if (0 == strcmp(method, "POST") && 0 == strcmp(url, "/api/clientes")) {
        return handle_post_cliente(connection, con_info->post_data);
    } 
    else if (0 == strcmp(method, "GET") && 0 == strncmp(url, "/api/clientes/", 14)) {
        const char *client_id = url + 14; // Pular "/api/clientes/"
        return handle_get_cliente(connection, client_id);
    }
    else {
        return send_response(connection, HTTP_NOT_FOUND, "application/json", 
                           "{\"error\": \"Endpoint não encontrado\"}");
    }
}

/**
 * Processa POST /api/clientes
 */
int handle_post_cliente(struct MHD_Connection *connection, const char *upload_data) {
    printf("[API] POST /api/clientes\n");

    if (!upload_data || strlen(upload_data) == 0) {
        return send_response(connection, HTTP_BAD_REQUEST, "application/json", 
                           "{\"error\": \"Dados JSON obrigatórios\"}");
    }

    // Parsear JSON
    json_object *json_obj = json_tokener_parse(upload_data);
    if (!json_obj) {
        return send_response(connection, HTTP_BAD_REQUEST, "application/json", 
                           "{\"error\": \"JSON inválido\"}");
    }

    // Extrair dados do cliente
    Cliente client;
    memset(&client, 0, sizeof(Cliente));

    json_object *nome_obj, *email_obj, *cpf_obj;
    
    if (!json_object_object_get_ex(json_obj, "nome", &nome_obj) ||
        !json_object_object_get_ex(json_obj, "email", &email_obj) ||
        !json_object_object_get_ex(json_obj, "cpf", &cpf_obj)) {
        
        json_object_put(json_obj);
        return send_response(connection, HTTP_BAD_REQUEST, "application/json", 
                           "{\"error\": \"Campos obrigatórios: nome, email, cpf\"}");
    }

    strncpy(client.nome, json_object_get_string(nome_obj), sizeof(client.nome) - 1);
    strncpy(client.email, json_object_get_string(email_obj), sizeof(client.email) - 1);
    strncpy(client.cpf, json_object_get_string(cpf_obj), sizeof(client.cpf) - 1);

    json_object_put(json_obj);

    // Validações simples
    if (strlen(client.nome) == 0 || strlen(client.email) == 0 || strlen(client.cpf) == 0) {
        return send_response(connection, HTTP_BAD_REQUEST, "application/json", 
                           "{\"error\": \"Todos os campos devem ser preenchidos\"}");
    }

    printf("[API] Dados recebidos: Nome=%s, Email=%s, CPF=%s\n", 
           client.nome, client.email, client.cpf);

    // Criar requisição XML para o sistema legado
    XmlRequest *xml_request = create_client_xml_request(&client, MASTER_KEY);
    if (!xml_request) {
        return send_response(connection, HTTP_INTERNAL_ERROR, "application/json", 
                           "{\"error\": \"Erro ao criar requisição XML\"}");
    }

    // Enviar para o sistema legado
    XmlResponse *xml_response = legacy_process_client_registration(xml_request);
    
    free_xml_request(xml_request);

    if (!xml_response) {
        return send_response(connection, HTTP_INTERNAL_ERROR, "application/json", 
                           "{\"error\": \"Erro no sistema legado\"}");
    }

    // Preparar resposta JSON
    char json_response[1024];
    if (xml_response->success) {
        // Extrair ID do cliente da resposta XML
        int client_id = 0;
        char *id_start = strstr(xml_response->xml_content, "<ClientID>");
        if (id_start) {
            id_start += 10;
            char *id_end = strstr(id_start, "</ClientID>");
            if (id_end) {
                char id_str[16];
                int len = id_end - id_start;
                if (len < 16) {
                    strncpy(id_str, id_start, len);
                    id_str[len] = '\0';
                    client_id = atoi(id_str);
                }
            }
        }

        snprintf(json_response, sizeof(json_response),
            "{"
            "\"success\": true,"
            "\"message\": \"Cliente cadastrado com sucesso\","
            "\"client_id\": %d,"
            "\"timestamp\": %ld"
            "}",
            client_id, time(NULL)
        );

        printf("[API] Cliente cadastrado com sucesso: ID=%d\n", client_id);
        
        free_xml_response(xml_response);
        return send_response(connection, HTTP_CREATED, "application/json", json_response);
    } else {
        snprintf(json_response, sizeof(json_response),
            "{"
            "\"success\": false,"
            "\"message\": \"Erro ao cadastrar cliente\","
            "\"error\": \"%s\""
            "}",
            xml_response->error_message
        );

        free_xml_response(xml_response);
        return send_response(connection, HTTP_INTERNAL_ERROR, "application/json", json_response);
    }
}

/**
 * Processa GET /api/clientes/{id}
 */
int handle_get_cliente(struct MHD_Connection *connection, const char *client_id_str) {
    printf("[API] GET /api/clientes/%s\n", client_id_str);

    // Validar ID
    int client_id = atoi(client_id_str);
    if (client_id <= 0) {
        return send_response(connection, HTTP_BAD_REQUEST, "application/json", 
                           "{\"error\": \"ID do cliente inválido\"}");
    }

    // Criar requisição XML para consulta
    XmlRequest *xml_request = create_query_xml_request(client_id);
    if (!xml_request) {
        return send_response(connection, HTTP_INTERNAL_ERROR, "application/json", 
                           "{\"error\": \"Erro ao criar requisição XML\"}");
    }

    // Enviar para o sistema legado
    XmlResponse *xml_response = legacy_process_client_query(xml_request);
    
    free_xml_request(xml_request);

    if (!xml_response) {
        return send_response(connection, HTTP_INTERNAL_ERROR, "application/json", 
                           "{\"error\": \"Erro no sistema legado\"}");
    }

    // Preparar resposta JSON
    char json_response[2048];
    if (xml_response->success) {
        // Parsear cliente da resposta XML
        Cliente *client = parse_client_from_xml_response(xml_response, MASTER_KEY);
        
        if (client) {
            snprintf(json_response, sizeof(json_response),
                "{"
                "\"success\": true,"
                "\"client\": {"
                "\"id\": %d,"
                "\"nome\": \"%s\","
                "\"email\": \"%s\","
                "\"cpf\": \"%s\""
                "},"
                "\"timestamp\": %ld"
                "}",
                client->id, client->nome, client->email, client->cpf, time(NULL)
            );

            printf("[API] Cliente encontrado: ID=%d, Nome=%s\n", client->id, client->nome);
            
            free(client);
            free_xml_response(xml_response);
            return send_response(connection, HTTP_OK, "application/json", json_response);
        }
    }

    // Cliente não encontrado ou erro
    snprintf(json_response, sizeof(json_response),
        "{"
        "\"success\": false,"
        "\"message\": \"Cliente não encontrado\","
        "\"client_id\": %d"
        "}",
        client_id
    );

    free_xml_response(xml_response);
    return send_response(connection, HTTP_NOT_FOUND, "application/json", json_response);
}

/**
 * Valida autenticação via token
 */
int validate_authentication(struct MHD_Connection *connection) {
    const char *auth_header = MHD_lookup_connection_value(connection, MHD_HEADER_KIND, "Authorization");
    
    if (!auth_header) {
        printf("[AUTH] Header Authorization não encontrado\n");
        return 0;
    }

    // Verificar formato "Bearer token"
    if (strncmp(auth_header, "Bearer ", 7) != 0) {
        printf("[AUTH] Formato de token inválido\n");
        return 0;
    }

    const char *token = auth_header + 7; // Pular "Bearer "
    
    if (strcmp(token, API_TOKEN) != 0) {
        printf("[AUTH] Token inválido: %s\n", token);
        return 0;
    }

#ifdef DEBUG
    printf("[AUTH] Token válido\n");
#endif
    return 1;
}

/**
 * Envia resposta HTTP
 */
int send_response(struct MHD_Connection *connection, int status_code, 
                 const char *content_type, const char *content) {
    struct MHD_Response *response;
    int ret;

    response = MHD_create_response_from_buffer(
        strlen(content),
        (void *)content,
        MHD_RESPMEM_MUST_COPY
    );

    if (!response) {
        return MHD_NO;
    }

    // Adicionar headers
    MHD_add_response_header(response, "Content-Type", content_type);
    MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
    MHD_add_response_header(response, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    MHD_add_response_header(response, "Access-Control-Allow-Headers", "Authorization, Content-Type");

    ret = MHD_queue_response(connection, status_code, response);
    MHD_destroy_response(response);

#ifdef DEBUG
    printf("[HTTP] Resposta enviada: Status=%d, Tamanho=%zu bytes\n", status_code, strlen(content));
#endif

    return ret;
}

/**
 * Cleanup para conexões
 */
void request_completed(void *cls, struct MHD_Connection *connection, void **con_cls,
                      enum MHD_RequestTerminationCode toe) {
    struct connection_info_struct *con_info = *con_cls;

    if (NULL == con_info) {
        return;
    }

    if (con_info->connection_type == POST) {
        if (NULL != con_info->postprocessor) {
            MHD_destroy_post_processor(con_info->postprocessor);
        }
    }

    if (con_info->answer_string) {
        free(con_info->answer_string);
    }

    free(con_info);
    *con_cls = NULL;
}

/**
 * Função main
 */
int main() {
    printf("Compilado em %s às %s\n", __DATE__, __TIME__);
    
    if (!start_server()) {
        printf("Erro: Falha ao iniciar servidor\n");
        return 1;
    }

    return 0;
}