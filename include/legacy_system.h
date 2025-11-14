#ifndef LEGACY_SYSTEM_H
#define LEGACY_SYSTEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "middleware.h"
#include "xml_processor.h"

// Simulação de banco de dados em memória
#define MAX_CLIENTS 1000

// Estrutura para simulação do sistema legado
typedef struct {
    Cliente clients[MAX_CLIENTS];
    int client_count;
    int next_id;
} LegacyDatabase;

// Protótipos das funções do sistema legado
int legacy_system_init(void);
void legacy_system_cleanup(void);

XmlResponse* legacy_process_client_registration(const XmlRequest *request);
XmlResponse* legacy_process_client_query(const XmlRequest *request);

// Funções auxiliares do sistema legado
int legacy_save_client(const Cliente *client);
Cliente* legacy_find_client_by_id(int client_id);

// Funções utilitárias para o banco simulado
void legacy_database_init(void);
void legacy_database_print_stats(void);

// Instância global do banco simulado
extern LegacyDatabase *legacy_db;

#endif // LEGACY_SYSTEM_H