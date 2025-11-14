#include "xml_processor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Cria requisição XML para cadastro de cliente
 */
XmlRequest* create_client_xml_request(const Cliente *client, const unsigned char *key) {
    if (!client || !key) {
        return NULL;
    }

    XmlRequest *request = malloc(sizeof(XmlRequest));
    if (!request) {
        return NULL;
    }

    // Criptografar CPF
    EncryptedData *encrypted_cpf = encrypt_data(client->cpf, key);
    if (!encrypted_cpf) {
        free(request);
        return NULL;
    }

    // Converter dados criptografados para Base64
    char *cpf_base64 = base64_encode(encrypted_cpf->data, encrypted_cpf->length);
    char *iv_base64 = base64_encode(encrypted_cpf->iv, AES_IV_SIZE);

    if (!cpf_base64 || !iv_base64) {
        free_encrypted_data(encrypted_cpf);
        free(request);
        if (cpf_base64) free(cpf_base64);
        if (iv_base64) free(iv_base64);
        return NULL;
    }

    // Escapar dados para XML
    char *nome_escaped = xml_escape(client->nome);
    char *email_escaped = xml_escape(client->email);

    // Montar XML
    request->xml_content = malloc(MAX_XML_SIZE);
    if (!request->xml_content) {
        free_encrypted_data(encrypted_cpf);
        free(request);
        free(cpf_base64);
        free(iv_base64);
        free(nome_escaped);
        free(email_escaped);
        return NULL;
    }

    snprintf(request->xml_content, MAX_XML_SIZE,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<LegacyRequest>\n"
        "  <Operation>CREATE_CLIENT</Operation>\n"
        "  <Timestamp>%ld</Timestamp>\n"
        "  <Client>\n"
        "    <Nome>%s</Nome>\n"
        "    <Email>%s</Email>\n"
        "    <CPF>\n"
        "      <EncryptedData>%s</EncryptedData>\n"
        "      <IV>%s</IV>\n"
        "      <Algorithm>AES-256-CBC</Algorithm>\n"
        "    </CPF>\n"
        "  </Client>\n"
        "</LegacyRequest>",
        time(NULL),
        nome_escaped ? nome_escaped : client->nome,
        email_escaped ? email_escaped : client->email,
        cpf_base64,
        iv_base64
    );

    request->content_length = strlen(request->xml_content);

    // Limpeza
    free_encrypted_data(encrypted_cpf);
    free(cpf_base64);
    free(iv_base64);
    free(nome_escaped);
    free(email_escaped);

#ifdef DEBUG
    printf("[XML] Requisição XML criada:\n%s\n", request->xml_content);
#endif

    return request;
}

/**
 * Cria requisição XML para consulta de cliente
 */
XmlRequest* create_query_xml_request(int client_id) {
    XmlRequest *request = malloc(sizeof(XmlRequest));
    if (!request) {
        return NULL;
    }

    request->xml_content = malloc(MAX_XML_SIZE);
    if (!request->xml_content) {
        free(request);
        return NULL;
    }

    snprintf(request->xml_content, MAX_XML_SIZE,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<LegacyRequest>\n"
        "  <Operation>QUERY_CLIENT</Operation>\n"
        "  <Timestamp>%ld</Timestamp>\n"
        "  <Query>\n"
        "    <ClientID>%d</ClientID>\n"
        "  </Query>\n"
        "</LegacyRequest>",
        time(NULL),
        client_id
    );

    request->content_length = strlen(request->xml_content);

#ifdef DEBUG
    printf("[XML] Requisição de consulta XML criada:\n%s\n", request->xml_content);
#endif

    return request;
}

/**
 * Processa uma requisição XML (simulação)
 */
XmlResponse* process_xml_request(const XmlRequest *request) {
    if (!request || !request->xml_content) {
        return NULL;
    }

    XmlResponse *response = malloc(sizeof(XmlResponse));
    if (!response) {
        return NULL;
    }

    response->xml_content = malloc(MAX_XML_SIZE);
    if (!response->xml_content) {
        free(response);
        return NULL;
    }

    response->success = 1;
    response->error_message[0] = '\0';

    // Análise simples para determinar tipo de operação
    if (strstr(request->xml_content, "<Operation>CREATE_CLIENT</Operation>")) {
        // Simulação de resposta para criação de cliente
        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>SUCCESS</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Result>\n"
            "    <ClientID>%d</ClientID>\n"
            "    <Message>Cliente cadastrado com sucesso</Message>\n"
            "  </Result>\n"
            "</LegacyResponse>",
            time(NULL),
            rand() % 10000 + 1  // ID aleatório para simulação
        );
    } else if (strstr(request->xml_content, "<Operation>QUERY_CLIENT</Operation>")) {
        // Simulação de resposta para consulta de cliente
        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>SUCCESS</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Client>\n"
            "    <ID>123</ID>\n"
            "    <Nome>João Silva</Nome>\n"
            "    <Email>joao.silva@email.com</Email>\n"
            "    <CPF>\n"
            "      <EncryptedData>U2FsdGVkX1+abc123def456</EncryptedData>\n"
            "      <IV>1234567890abcdef</IV>\n"
            "      <Algorithm>AES-256-CBC</Algorithm>\n"
            "    </CPF>\n"
            "  </Client>\n"
            "</LegacyResponse>",
            time(NULL)
        );
    } else {
        response->success = 0;
        strcpy(response->error_message, "Operação não reconhecida");
        snprintf(response->xml_content, MAX_XML_SIZE,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<LegacyResponse>\n"
            "  <Status>ERROR</Status>\n"
            "  <Timestamp>%ld</Timestamp>\n"
            "  <Error>\n"
            "    <Code>400</Code>\n"
            "    <Message>%s</Message>\n"
            "  </Error>\n"
            "</LegacyResponse>",
            time(NULL),
            response->error_message
        );
    }

    response->content_length = strlen(response->xml_content);

#ifdef DEBUG
    printf("[XML] Resposta XML processada:\n%s\n", response->xml_content);
#endif

    return response;
}

/**
 * Extrai dados do cliente de uma resposta XML
 */
Cliente* parse_client_from_xml_response(const XmlResponse *response, const unsigned char *key) {
    if (!response || !response->xml_content || !key) {
        return NULL;
    }

    Cliente *client = malloc(sizeof(Cliente));
    if (!client) {
        return NULL;
    }

    // Parsing simples - em um projeto real, usaríamos uma biblioteca XML como libxml2
    char *xml = response->xml_content;
    
    // Extrair ID
    char *id_start = strstr(xml, "<ID>");
    if (id_start) {
        id_start += 4;
        char *id_end = strstr(id_start, "</ID>");
        if (id_end) {
            char id_str[16];
            int len = id_end - id_start;
            if (len < 16) {
                strncpy(id_str, id_start, len);
                id_str[len] = '\0';
                client->id = atoi(id_str);
            }
        }
    }

    // Extrair Nome
    char *nome_start = strstr(xml, "<Nome>");
    if (nome_start) {
        nome_start += 6;
        char *nome_end = strstr(nome_start, "</Nome>");
        if (nome_end) {
            int len = nome_end - nome_start;
            if (len < sizeof(client->nome)) {
                strncpy(client->nome, nome_start, len);
                client->nome[len] = '\0';
            }
        }
    }

    // Extrair Email
    char *email_start = strstr(xml, "<Email>");
    if (email_start) {
        email_start += 7;
        char *email_end = strstr(email_start, "</Email>");
        if (email_end) {
            int len = email_end - email_start;
            if (len < sizeof(client->email)) {
                strncpy(client->email, email_start, len);
                client->email[len] = '\0';
            }
        }
    }

    // Para o CPF criptografado, seria necessário extrair e descriptografar
    // Por simplicidade, vamos usar um valor padrão
    strcpy(client->cpf, "***.***.***-**");

#ifdef DEBUG
    printf("[XML] Cliente extraído: ID=%d, Nome=%s, Email=%s\n", 
           client->id, client->nome, client->email);
#endif

    return client;
}

/**
 * Libera memória de requisição XML
 */
void free_xml_request(XmlRequest *request) {
    if (request) {
        if (request->xml_content) {
            free(request->xml_content);
        }
        free(request);
    }
}

/**
 * Libera memória de resposta XML
 */
void free_xml_response(XmlResponse *response) {
    if (response) {
        if (response->xml_content) {
            free(response->xml_content);
        }
        free(response);
    }
}

/**
 * Escapa caracteres especiais para XML
 */
char* xml_escape(const char *input) {
    if (!input) {
        return NULL;
    }

    int len = strlen(input);
    char *escaped = malloc(len * 6 + 1); // Pior caso: todos os caracteres precisam ser escapados
    if (!escaped) {
        return NULL;
    }

    int j = 0;
    for (int i = 0; i < len; i++) {
        switch (input[i]) {
            case '&':
                strcpy(&escaped[j], "&amp;");
                j += 5;
                break;
            case '<':
                strcpy(&escaped[j], "&lt;");
                j += 4;
                break;
            case '>':
                strcpy(&escaped[j], "&gt;");
                j += 4;
                break;
            case '"':
                strcpy(&escaped[j], "&quot;");
                j += 6;
                break;
            case '\'':
                strcpy(&escaped[j], "&apos;");
                j += 6;
                break;
            default:
                escaped[j++] = input[i];
                break;
        }
    }
    escaped[j] = '\0';

    return escaped;
}

/**
 * Remove escape de caracteres XML
 */
char* xml_unescape(const char *input) {
    if (!input) {
        return NULL;
    }

    int len = strlen(input);
    char *unescaped = malloc(len + 1);
    if (!unescaped) {
        return NULL;
    }

    int j = 0;
    for (int i = 0; i < len; i++) {
        if (input[i] == '&') {
            if (strncmp(&input[i], "&amp;", 5) == 0) {
                unescaped[j++] = '&';
                i += 4;
            } else if (strncmp(&input[i], "&lt;", 4) == 0) {
                unescaped[j++] = '<';
                i += 3;
            } else if (strncmp(&input[i], "&gt;", 4) == 0) {
                unescaped[j++] = '>';
                i += 3;
            } else if (strncmp(&input[i], "&quot;", 6) == 0) {
                unescaped[j++] = '"';
                i += 5;
            } else if (strncmp(&input[i], "&apos;", 6) == 0) {
                unescaped[j++] = '\'';
                i += 5;
            } else {
                unescaped[j++] = input[i];
            }
        } else {
            unescaped[j++] = input[i];
        }
    }
    unescaped[j] = '\0';

    return unescaped;
}