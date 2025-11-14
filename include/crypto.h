#ifndef CRYPTO_H
#define CRYPTO_H

#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <string.h>

// Configurações de criptografia
#define AES_KEY_SIZE 32  // AES-256
#define AES_IV_SIZE 16   // Tamanho do IV para AES
#define MAX_ENCRYPTED_SIZE 1024

// Estrutura para dados criptografados
typedef struct {
    unsigned char *data;
    int length;
    unsigned char iv[AES_IV_SIZE];
} EncryptedData;

// Protótipos das funções de criptografia
int crypto_init(void);
void crypto_cleanup(void);

EncryptedData* encrypt_data(const char *plaintext, const unsigned char *key);
char* decrypt_data(EncryptedData *encrypted_data, const unsigned char *key);

void free_encrypted_data(EncryptedData *data);

// Funções utilitárias
int generate_random_key(unsigned char *key, int key_size);
void print_hex(const unsigned char *data, int len);
char* base64_encode(const unsigned char *input, int length);
unsigned char* base64_decode(const char *input, int *output_length);

// Chave fixa para o exercício (em produção, seria gerenciada de forma segura)
extern const unsigned char MASTER_KEY[AES_KEY_SIZE];

#endif // CRYPTO_H