#ifndef XML_PROCESSOR_H
#define XML_PROCESSOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "middleware.h"
#include "crypto.h"

// Tamanho máximo para XML
#define MAX_XML_SIZE 2048

// Estrutura para requisição XML
typedef struct {
    char *xml_content;
    int content_length;
} XmlRequest;

// Estrutura para resposta XML
typedef struct {
    char *xml_content;
    int content_length;
    int success;
    char error_message[256];
} XmlResponse;

// Protótipos das funções XML
XmlRequest* create_client_xml_request(const Cliente *client, const unsigned char *key);
XmlRequest* create_query_xml_request(int client_id);

XmlResponse* process_xml_request(const XmlRequest *request);

Cliente* parse_client_from_xml_response(const XmlResponse *response, const unsigned char *key);

// Funções utilitárias
void free_xml_request(XmlRequest *request);
void free_xml_response(XmlResponse *response);

// Funções auxiliares para escape/unescape XML
char* xml_escape(const char *input);
char* xml_unescape(const char *input);

#endif // XML_PROCESSOR_H