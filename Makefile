# Web Service Middleware com Criptografia AES
# Compilador e flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
LDFLAGS = -lmicrohttpd -ljson-c -lssl -lcrypto

# Diretórios
SRC_DIR = src
INCLUDE_DIR = include
OBJ_DIR = obj
BIN_DIR = bin

# Arquivos fonte
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# Executável principal
TARGET = $(BIN_DIR)/middleware

# Regra principal
all: directories $(TARGET)

# Criar diretórios se não existirem
directories:
	@mkdir -p $(OBJ_DIR) $(BIN_DIR)

# Regra para criar o executável
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Build concluído: $(TARGET)"

# Regra para compilar arquivos objeto
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpeza
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
	@echo "Arquivos temporários removidos"

# Executar o middleware
run: $(TARGET)
	./$(TARGET)

# Executar com debug
debug: CFLAGS += -g -DDEBUG
debug: clean $(TARGET)

# Instalar dependências no Ubuntu/Debian
install-deps:
	sudo apt-get update
	sudo apt-get install -y libmicrohttpd-dev libjson-c-dev libssl-dev

# Para Windows (usando MSYS2/MinGW)
install-deps-windows:
	pacman -S mingw-w64-x86_64-libmicrohttpd mingw-w64-x86_64-json-c mingw-w64-x86_64-openssl

# Ajuda
help:
	@echo "Comandos disponíveis:"
	@echo "  make all          - Compila o projeto"
	@echo "  make clean        - Remove arquivos temporários"
	@echo "  make run          - Executa o middleware"
	@echo "  make debug        - Compila com símbolos de debug"
	@echo "  make install-deps - Instala dependências (Linux)"
	@echo "  make install-deps-windows - Instala dependências (Windows/MSYS2)"

.PHONY: all clean run debug directories help install-deps install-deps-windows