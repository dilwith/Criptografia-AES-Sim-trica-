#include "crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>

// Chave fixa para o exercício (32 bytes para AES-256)
const unsigned char MASTER_KEY[AES_KEY_SIZE] = {
    0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
    0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c,
    0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6,
    0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c
};

/**
 * Inicializa o sistema de criptografia OpenSSL
 */
int crypto_init(void) {
    OpenSSL_add_all_algorithms();
    return 1;
}

/**
 * Limpa recursos do OpenSSL
 */
void crypto_cleanup(void) {
    EVP_cleanup();
}

/**
 * Criptografa uma string usando AES-256-CBC
 */
EncryptedData* encrypt_data(const char *plaintext, const unsigned char *key) {
    if (!plaintext || !key) {
        return NULL;
    }

    EncryptedData *result = malloc(sizeof(EncryptedData));
    if (!result) {
        return NULL;
    }

    // Gerar IV aleatório
    if (RAND_bytes(result->iv, AES_IV_SIZE) != 1) {
        free(result);
        return NULL;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        free(result);
        return NULL;
    }

    // Inicializar contexto de criptografia
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, result->iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(result);
        return NULL;
    }

    int len;
    int ciphertext_len;
    int plaintext_len = strlen(plaintext);

    // Alocar buffer para texto criptografado (com padding)
    result->data = malloc(plaintext_len + AES_BLOCK_SIZE);
    if (!result->data) {
        EVP_CIPHER_CTX_free(ctx);
        free(result);
        return NULL;
    }

    // Criptografar dados
    if (EVP_EncryptUpdate(ctx, result->data, &len, (unsigned char*)plaintext, plaintext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(result->data);
        free(result);
        return NULL;
    }
    ciphertext_len = len;

    // Finalizar criptografia (padding)
    if (EVP_EncryptFinal_ex(ctx, result->data + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(result->data);
        free(result);
        return NULL;
    }
    ciphertext_len += len;

    result->length = ciphertext_len;

    EVP_CIPHER_CTX_free(ctx);

#ifdef DEBUG
    printf("[CRYPTO] Texto criptografado (%d bytes)\n", ciphertext_len);
    printf("[CRYPTO] IV: ");
    print_hex(result->iv, AES_IV_SIZE);
#endif

    return result;
}

/**
 * Descriptografa dados usando AES-256-CBC
 */
char* decrypt_data(EncryptedData *encrypted_data, const unsigned char *key) {
    if (!encrypted_data || !encrypted_data->data || !key) {
        return NULL;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return NULL;
    }

    // Inicializar contexto de descriptografia
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, encrypted_data->iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return NULL;
    }

    char *plaintext = malloc(encrypted_data->length + 1);
    if (!plaintext) {
        EVP_CIPHER_CTX_free(ctx);
        return NULL;
    }

    int len;
    int plaintext_len;

    // Descriptografar dados
    if (EVP_DecryptUpdate(ctx, (unsigned char*)plaintext, &len, encrypted_data->data, encrypted_data->length) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(plaintext);
        return NULL;
    }
    plaintext_len = len;

    // Finalizar descriptografia (remover padding)
    if (EVP_DecryptFinal_ex(ctx, (unsigned char*)plaintext + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        free(plaintext);
        return NULL;
    }
    plaintext_len += len;

    plaintext[plaintext_len] = '\0';

    EVP_CIPHER_CTX_free(ctx);

#ifdef DEBUG
    printf("[CRYPTO] Texto descriptografado: %s\n", plaintext);
#endif

    return plaintext;
}

/**
 * Libera memória de dados criptografados
 */
void free_encrypted_data(EncryptedData *data) {
    if (data) {
        if (data->data) {
            free(data->data);
        }
        free(data);
    }
}

/**
 * Gera uma chave aleatória
 */
int generate_random_key(unsigned char *key, int key_size) {
    return RAND_bytes(key, key_size);
}

/**
 * Imprime dados em hexadecimal (para debug)
 */
void print_hex(const unsigned char *data, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}

/**
 * Codifica dados em Base64
 */
char* base64_encode(const unsigned char *input, int length) {
    BIO *bio, *b64;
    BUF_MEM *buffer_ptr;

    b64 = BIO_new(BIO_f_base64());
    bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);

    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(bio, input, length);
    BIO_flush(bio);
    BIO_get_mem_ptr(bio, &buffer_ptr);

    char *output = malloc(buffer_ptr->length + 1);
    if (output) {
        memcpy(output, buffer_ptr->data, buffer_ptr->length);
        output[buffer_ptr->length] = '\0';
    }

    BIO_free_all(bio);
    return output;
}

/**
 * Decodifica dados Base64
 */
unsigned char* base64_decode(const char *input, int *output_length) {
    BIO *bio, *b64;
    int decode_len = strlen(input);
    unsigned char *buffer = malloc(decode_len);

    bio = BIO_new_mem_buf((void*)input, -1);
    b64 = BIO_new(BIO_f_base64());
    bio = BIO_push(b64, bio);

    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    *output_length = BIO_read(bio, buffer, decode_len);

    BIO_free_all(bio);
    return buffer;
}