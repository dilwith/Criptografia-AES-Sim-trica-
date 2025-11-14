#include "legacy_system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Instância global do banco de dados simulado
LegacyDatabase *legacy_db = NULL;

/**
 * Inicializa o sistema legado
 */
int legacy_system_init(void) {
    printf("[LEGACY] Inicializando sistema legado...\n");
    
    legacy_db = malloc(sizeof(LegacyDatabase));
    if (!legacy_db) {
        printf("[LEGACY] Erro: Falha ao alocar memória para o banco de dados\n");
        return 0;
    }

    legacy_database_init();
    
    printf("[LEGACY] Sistema legado inicializado com sucesso\n");
    return 1;
}

/**
 * Limpa recursos do sistema legado
 */
void legacy_system_cleanup(void) {
    printf("[LEGACY] Finalizando sistema legado...\n");
    
    if (legacy_db) {
        legacy_database_print_stats();
        free(legacy_db);
        legacy_db = NULL;
    }
    
    printf("[LEGACY] Sistema legado finalizado\n");
}

/**
 * Processa registro de cliente no sistema legado
 */
XmlResponse* legacy_process_client_registration(const XmlRequest *request) {
    if (!request || !request->xml_content) {
        printf("[LEGACY] Erro: Requisição inválida\n");
        return NULL;
    }

    printf("[LEGACY] Processando cadastro de cliente...\n");

    XmlResponse *response = malloc(sizeof(XmlResponse));
    if (!response) {
        return NULL;
    }

    response->xml_content = malloc(MAX_XML_SIZE);
    if (!response->xml_content) {
        free(response);
        return NULL;
    }

    // Parsing simples do XML para extrair dados do cliente
    Cliente new_client;
    memset(&new_client, 0, sizeof(Cliente));

    // Extrair nome
    char *nome_start = strstr(request->xml_content, "<Nome>");
    if (nome_start) {
        nome_start += 6;
        char *nome_end = strstr(nome_start, "</Nome>");
        if (nome_end) {
            int len = nome_end - nome_start;
            if (len < sizeof(new_client.nome)) {
                strncpy(new_client.nome, nome_start, len);
                new_client.nome[len] = '\0';
            }
        }
    }

    // Extrair email
    char *email_start = strstr(request->xml_content, "<Email>");
    if (email_start) {
        email_start += 7;
        char *email_end = strstr(email_start, "</Email>");
        if (email_end) {
            int len = email_end - email_start;
            if (len < sizeof(new_client.email)) {
                strncpy(new_client.email, email_start, len);
                new_client.email[len] = '\0';
            }
        }
    }

    // Para o CPF, vamos extrair os dados criptografados (simulação)
    char *cpf_data = strstr(request->xml_content, "<EncryptedData>");
    if (cpf_data) {
        // Em um sistema real, descriptografaríamos aqui
        strcpy(new_client.cpf, "123.456.789-00"); // CPF simulado
    }

    // Salvar cliente no "banco de dados"
    int client_id = legacy_save_client(&new_client);

    if (client_id > 0) {
        response->success = 1;
        response->error_message[0] = '\0';

        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>SUCCESS</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Operation>CLIENT_CREATED</Operation>\n"
            "  <Result>\n"
            "    <ClientID>%d</ClientID>\n"
            "    <Message>Cliente cadastrado com sucesso no sistema legado</Message>\n"
            "    <ProcessedBy>LegacySystem v1.0</ProcessedBy>\n"
            "  </Result>\n"
            "</LegacyResponse>",
            time(NULL),
            client_id
        );

        printf("[LEGACY] Cliente cadastrado: ID=%d, Nome=%s\n", client_id, new_client.nome);
    } else {
        response->success = 0;
        strcpy(response->error_message, "Falha ao salvar cliente");

        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>ERROR</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Operation>CLIENT_CREATION_FAILED</Operation>\n"
            "  <Error>\n"
            "    <Code>500</Code>\n"
            "    <Message>%s</Message>\n"
            "  </Error>\n"
            "</LegacyResponse>",
            time(NULL),
            response->error_message
        );

        printf("[LEGACY] Erro ao cadastrar cliente\n");
    }

    response->content_length = strlen(response->xml_content);

#ifdef DEBUG
    printf("[LEGACY] Resposta de cadastro:\n%s\n", response->xml_content);
#endif

    return response;
}

/**
 * Processa consulta de cliente no sistema legado
 */
XmlResponse* legacy_process_client_query(const XmlRequest *request) {
    if (!request || !request->xml_content) {
        printf("[LEGACY] Erro: Requisição de consulta inválida\n");
        return NULL;
    }

    printf("[LEGACY] Processando consulta de cliente...\n");

    XmlResponse *response = malloc(sizeof(XmlResponse));
    if (!response) {
        return NULL;
    }

    response->xml_content = malloc(MAX_XML_SIZE);
    if (!response->xml_content) {
        free(response);
        return NULL;
    }

    // Extrair ID do cliente da requisição
    int client_id = 0;
    char *id_start = strstr(request->xml_content, "<ClientID>");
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

    // Buscar cliente no "banco de dados"
    Cliente *client = legacy_find_client_by_id(client_id);

    if (client) {
        response->success = 1;
        response->error_message[0] = '\0';

        // Simular dados criptografados para o CPF
        EncryptedData *encrypted_cpf = encrypt_data(client->cpf, MASTER_KEY);
        char *cpf_base64 = NULL;
        char *iv_base64 = NULL;

        if (encrypted_cpf) {
            cpf_base64 = base64_encode(encrypted_cpf->data, encrypted_cpf->length);
            iv_base64 = base64_encode(encrypted_cpf->iv, AES_IV_SIZE);
        }

        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>SUCCESS</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Operation>CLIENT_QUERY</Operation>\n"
            "  <Client>\n"
            "    <ID>%d</ID>\n"
            "    <Nome>%s</Nome>\n"
            "    <Email>%s</Email>\n"
            "    <CPF>\n"
            "      <EncryptedData>%s</EncryptedData>\n"
            "      <IV>%s</IV>\n"
            "      <Algorithm>AES-256-CBC</Algorithm>\n"
            "    </CPF>\n"
            "    <CreatedBy>LegacySystem v1.0</CreatedBy>\n"
            "  </Client>\n"
            "</LegacyResponse>",
            time(NULL),
            client->id,
            client->nome,
            client->email,
            cpf_base64 ? cpf_base64 : "encrypted_data_here",
            iv_base64 ? iv_base64 : "iv_here"
        );

        printf("[LEGACY] Cliente encontrado: ID=%d, Nome=%s\n", client->id, client->nome);

        // Limpeza
        if (encrypted_cpf) {
            free_encrypted_data(encrypted_cpf);
        }
        if (cpf_base64) free(cpf_base64);
        if (iv_base64) free(iv_base64);

    } else {
        response->success = 0;
        strcpy(response->error_message, "Cliente não encontrado");

        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>ERROR</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Operation>CLIENT_QUERY_FAILED</Operation>\n"
            "  <Error>\n"
            "    <Code>404</Code>\n"
            "    <Message>Cliente com ID %d não encontrado</Message>\n"
            "  </Error>\n"
            "</LegacyResponse>",
            time(NULL),
            client_id
        );

        printf("[LEGACY] Cliente não encontrado: ID=%d\n", client_id);
    }

    response->content_length = strlen(response->xml_content);

#ifdef DEBUG
    printf("[LEGACY] Resposta de consulta:\n%s\n", response->xml_content);
#endif

    return response;
}

/**
 * Salva cliente no banco simulado
 */
int legacy_save_client(const Cliente *client) {
    if (!legacy_db || !client) {
        return -1;
    }

    if (legacy_db->client_count >= MAX_CLIENTS) {
        printf("[LEGACY] Erro: Banco de dados cheio\n");
        return -1;
    }

    // Copiar dados do cliente
    Cliente *new_client = &legacy_db->clients[legacy_db->client_count];
    new_client->id = legacy_db->next_id++;
    strcpy(new_client->nome, client->nome);
    strcpy(new_client->email, client->email);
    strcpy(new_client->cpf, client->cpf);

    legacy_db->client_count++;

    printf("[LEGACY] Cliente salvo: ID=%d, Total de clientes=%d\n", 
           new_client->id, legacy_db->client_count);

    return new_client->id;
}

/**
 * Busca cliente por ID
 */
Cliente* legacy_find_client_by_id(int client_id) {
    if (!legacy_db) {
        return NULL;
    }

    for (int i = 0; i < legacy_db->client_count; i++) {
        if (legacy_db->clients[i].id == client_id) {
            return &legacy_db->clients[i];
        }
    }

    return NULL;
}

/**
 * Inicializa banco de dados simulado
 */
void legacy_database_init(void) {
    if (!legacy_db) {
        return;
    }

    memset(legacy_db, 0, sizeof(LegacyDatabase));
    legacy_db->next_id = 1;

    printf("[LEGACY] Banco de dados inicializado (capacidade: %d clientes)\n", MAX_CLIENTS);
}

/**
 * Imprime estatísticas do banco
 */
void legacy_database_print_stats(void) {
    if (!legacy_db) {
        return;
    }

    printf("[LEGACY] Estatísticas do banco de dados:\n");
    printf("[LEGACY] - Total de clientes cadastrados: %d\n", legacy_db->client_count);
    printf("[LEGACY] - Próximo ID disponível: %d\n", legacy_db->next_id);
    printf("[LEGACY] - Utilização: %.1f%%\n", 
           (float)legacy_db->client_count / MAX_CLIENTS * 100);

    if (legacy_db->client_count > 0) {
        printf("[LEGACY] - Primeiros clientes cadastrados:\n");
        int limit = legacy_db->client_count < 5 ? legacy_db->client_count : 5;
        for (int i = 0; i < limit; i++) {
            printf("[LEGACY]   ID=%d: %s (%s)\n", 
                   legacy_db->clients[i].id,
                   legacy_db->clients[i].nome,
                   legacy_db->clients[i].email);
        }
    }
}