/*
 * CAST-256 CLI Utility for Windows
 * Based on Bruce Schneier's "Applied Cryptography" implementation
 * 
 * Usage: cast256.exe [options]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "std_defs.h"

#define VERSION "1.0.0"
#define BLOCK_SIZE 16  // 128 bits

// Cipher modes
typedef enum {
    MODE_ECB,
    MODE_CBC
} CipherMode;

// Operation type
typedef enum {
    OP_ENCRYPT,
    OP_DECRYPT
} Operation;

// Global variables for IV (CBC mode)
static u4byte iv[4] = {0};

// Function prototypes
void print_usage(const char *program_name);
void print_version(void);
int parse_hex_key(const char *hex_str, u4byte *key, int *key_bits);
void print_hex(const u1byte *data, size_t len);
int encrypt_file_ecb(FILE *in, FILE *out, const u4byte *key, int key_bits);
int decrypt_file_ecb(FILE *in, FILE *out, const u4byte *key, int key_bits);
int encrypt_file_cbc(FILE *in, FILE *out, const u4byte *key, int key_bits);
int decrypt_file_cbc(FILE *in, FILE *out, const u4byte *key, int key_bits);
void generate_random_iv(void);

void print_usage(const char *program_name) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║            CAST-256 Encryption Utility v%s               ║\n", VERSION);
    printf("╚═══════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    printf("Usage: %s [options]\n\n", program_name);
    printf("Options:\n");
    printf("  -e, --encrypt        Encrypt mode (default)\n");
    printf("  -d, --decrypt        Decrypt mode\n");
    printf("  -i, --input <file>   Input file (required)\n");
    printf("  -o, --output <file>  Output file (required)\n");
    printf("  -k, --key <hex>      Encryption key in hex (128/192/256 bits)\n");
    printf("  -p, --password <pw>  Use password (will be hashed to key)\n");
    printf("  -m, --mode <mode>    Cipher mode: ecb, cbc (default: cbc)\n");
    printf("  --iv <hex>           Initialization vector for CBC (32 hex chars)\n");
    printf("  -h, --help           Show this help message\n");
    printf("  -v, --version        Show version information\n");
    printf("\n");
    printf("Examples:\n");
    printf("  # Encrypt with 256-bit key\n");
    printf("  %s -e -i plain.txt -o cipher.bin -k 0123456789ABCDEF...(64 hex chars)\n\n", program_name);
    printf("  # Decrypt with password\n");
    printf("  %s -d -i cipher.bin -o plain.txt -p MySecretPassword\n\n", program_name);
    printf("  # Encrypt with CBC mode and custom IV\n");
    printf("  %s -e -i data.bin -o encrypted.bin -k <key> --iv <32-hex-chars>\n\n", program_name);
    printf("\n");
}

void print_version(void) {
    printf("CAST-256 CLI v%s\n", VERSION);
    printf("Implementation by Dr. Brian Gladman\n");
    printf("Based on Bruce Schneier's Applied Cryptography\n");
}

// Parse hex string to key array
int parse_hex_key(const char *hex_str, u4byte *key, int *key_bits) {
    int len = strlen(hex_str);
    
    // Check valid key lengths (32, 48, or 64 hex chars for 128, 192, or 256 bits)
    if (len != 32 && len != 48 && len != 64) {
        fprintf(stderr, "Error: Key must be 32, 48, or 64 hex characters (128, 192, or 256 bits)\n");
        return 0;
    }
    
    *key_bits = (len / 2) * 8;
    
    // Parse hex string
    for (int i = 0; i < len / 8; i++) {
        if (sscanf(hex_str + i * 8, "%8lx", &key[i]) != 1) {
            fprintf(stderr, "Error: Invalid hex character in key\n");
            return 0;
        }
    }
    
    return 1;
}

// Simple hash function to convert password to key
void password_to_key(const char *password, u4byte *key, int key_words) {
    int len = strlen(password);
    u4byte hash = 0x12345678;
    
    // Initialize key
    for (int i = 0; i < key_words; i++) {
        key[i] = 0;
    }
    
    // Simple hash - in production, use proper KDF like PBKDF2
    for (int i = 0; i < len; i++) {
        hash = hash * 31 + (u1byte)password[i];
        key[i % key_words] ^= hash;
        hash = (hash << 13) | (hash >> 19);
    }
    
    // Additional mixing
    for (int round = 0; round < 1000; round++) {
        for (int i = 0; i < key_words; i++) {
            key[i] ^= (key[(i + 1) % key_words] >> 7) | (key[(i + 1) % key_words] << 25);
        }
    }
}

void print_hex(const u1byte *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

void generate_random_iv(void) {
    // Simple random IV generation (in production, use cryptographic RNG)
    srand((unsigned int)time(NULL));
    for (int i = 0; i < 4; i++) {
        iv[i] = ((u4byte)rand() << 16) | (u4byte)rand();
    }
}

// ECB mode encryption
int encrypt_file_ecb(FILE *in, FILE *out, const u4byte *key, int key_bits) {
    u4byte in_blk[4], out_blk[4];
    u1byte buffer[BLOCK_SIZE];
    size_t bytes_read;
    
    // Set encryption key
    set_key(key, key_bits);
    
    printf("Encrypting in ECB mode...\n");
    
    while ((bytes_read = fread(buffer, 1, BLOCK_SIZE, in)) > 0) {
        // Pad if necessary (PKCS#7 padding)
        if (bytes_read < BLOCK_SIZE) {
            u1byte pad_value = BLOCK_SIZE - bytes_read;
            memset(buffer + bytes_read, pad_value, pad_value);
            bytes_read = BLOCK_SIZE;
        }
        
        // Convert to u4byte array
        memcpy(in_blk, buffer, BLOCK_SIZE);
        
        // Encrypt block
        encrypt(in_blk, out_blk);
        
        // Write encrypted block
        if (fwrite(out_blk, 1, BLOCK_SIZE, out) != BLOCK_SIZE) {
            fprintf(stderr, "Error writing to output file\n");
            return 0;
        }
    }
    
    printf("Encryption complete!\n");
    return 1;
}

// ECB mode decryption
int decrypt_file_ecb(FILE *in, FILE *out, const u4byte *key, int key_bits) {
    u4byte in_blk[4], out_blk[4];
    u1byte buffer[BLOCK_SIZE];
    size_t bytes_read;
    long file_size, current_pos;
    
    // Get file size
    fseek(in, 0, SEEK_END);
    file_size = ftell(in);
    fseek(in, 0, SEEK_SET);
    
    if (file_size % BLOCK_SIZE != 0) {
        fprintf(stderr, "Error: Input file size is not a multiple of block size\n");
        return 0;
    }
    
    // Set decryption key
    set_key(key, key_bits);
    
    printf("Decrypting in ECB mode...\n");
    
    while ((bytes_read = fread(in_blk, 1, BLOCK_SIZE, in)) == BLOCK_SIZE) {
        current_pos = ftell(in);
        
        // Decrypt block
        decrypt(in_blk, out_blk);
        
        // Convert to byte array
        memcpy(buffer, out_blk, BLOCK_SIZE);
        
        // Handle padding on last block
        if (current_pos == file_size) {
            u1byte pad_value = buffer[BLOCK_SIZE - 1];
            if (pad_value > 0 && pad_value <= BLOCK_SIZE) {
                // Verify padding
                int valid_padding = 1;
                for (int i = BLOCK_SIZE - pad_value; i < BLOCK_SIZE; i++) {
                    if (buffer[i] != pad_value) {
                        valid_padding = 0;
                        break;
                    }
                }
                if (valid_padding) {
                    bytes_read = BLOCK_SIZE - pad_value;
                }
            }
        }
        
        // Write decrypted block
        if (fwrite(buffer, 1, bytes_read, out) != bytes_read) {
            fprintf(stderr, "Error writing to output file\n");
            return 0;
        }
    }
    
    printf("Decryption complete!\n");
    return 1;
}

// CBC mode encryption
int encrypt_file_cbc(FILE *in, FILE *out, const u4byte *key, int key_bits) {
    u4byte in_blk[4], out_blk[4], iv_copy[4];
    u1byte buffer[BLOCK_SIZE];
    size_t bytes_read;
    
    // Set encryption key
    set_key(key, key_bits);
    
    // Copy IV
    memcpy(iv_copy, iv, sizeof(iv));
    
    printf("Encrypting in CBC mode...\n");
    printf("IV: ");
    print_hex((u1byte*)iv, BLOCK_SIZE);
    
    // Write IV to output file
    if (fwrite(iv, 1, BLOCK_SIZE, out) != BLOCK_SIZE) {
        fprintf(stderr, "Error writing IV to output file\n");
        return 0;
    }
    
    while ((bytes_read = fread(buffer, 1, BLOCK_SIZE, in)) > 0) {
        // Pad if necessary
        if (bytes_read < BLOCK_SIZE) {
            u1byte pad_value = BLOCK_SIZE - bytes_read;
            memset(buffer + bytes_read, pad_value, pad_value);
            bytes_read = BLOCK_SIZE;
        }
        
        // Convert to u4byte array
        memcpy(in_blk, buffer, BLOCK_SIZE);
        
        // XOR with IV/previous ciphertext
        for (int i = 0; i < 4; i++) {
            in_blk[i] ^= iv_copy[i];
        }
        
        // Encrypt block
        encrypt(in_blk, out_blk);
        
        // Update IV for next block
        memcpy(iv_copy, out_blk, sizeof(iv_copy));
        
        // Write encrypted block
        if (fwrite(out_blk, 1, BLOCK_SIZE, out) != BLOCK_SIZE) {
            fprintf(stderr, "Error writing to output file\n");
            return 0;
        }
    }
    
    printf("Encryption complete!\n");
    return 1;
}

// CBC mode decryption
int decrypt_file_cbc(FILE *in, FILE *out, const u4byte *key, int key_bits) {
    u4byte in_blk[4], out_blk[4], iv_copy[4], next_iv[4];
    u1byte buffer[BLOCK_SIZE];
    size_t bytes_read;
    long file_size, current_pos;
    
    // Get file size
    fseek(in, 0, SEEK_END);
    file_size = ftell(in);
    fseek(in, 0, SEEK_SET);
    
    if (file_size < BLOCK_SIZE || (file_size % BLOCK_SIZE) != 0) {
        fprintf(stderr, "Error: Invalid encrypted file format\n");
        return 0;
    }
    
    // Read IV from file
    if (fread(iv_copy, 1, BLOCK_SIZE, in) != BLOCK_SIZE) {
        fprintf(stderr, "Error reading IV from input file\n");
        return 0;
    }
    
    printf("Decrypting in CBC mode...\n");
    printf("IV: ");
    print_hex((u1byte*)iv_copy, BLOCK_SIZE);
    
    // Set decryption key
    set_key(key, key_bits);
    
    while ((bytes_read = fread(in_blk, 1, BLOCK_SIZE, in)) == BLOCK_SIZE) {
        current_pos = ftell(in);
        
        // Save input block as next IV
        memcpy(next_iv, in_blk, sizeof(next_iv));
        
        // Decrypt block
        decrypt(in_blk, out_blk);
        
        // XOR with IV/previous ciphertext
        for (int i = 0; i < 4; i++) {
            out_blk[i] ^= iv_copy[i];
        }
        
        // Convert to byte array
        memcpy(buffer, out_blk, BLOCK_SIZE);
        
        // Update IV
        memcpy(iv_copy, next_iv, sizeof(iv_copy));
        
        // Handle padding on last block
        size_t write_len = BLOCK_SIZE;
        if (current_pos == file_size) {
            u1byte pad_value = buffer[BLOCK_SIZE - 1];
            if (pad_value > 0 && pad_value <= BLOCK_SIZE) {
                // Verify padding
                int valid_padding = 1;
                for (int i = BLOCK_SIZE - pad_value; i < BLOCK_SIZE; i++) {
                    if (buffer[i] != pad_value) {
                        valid_padding = 0;
                        break;
                    }
                }
                if (valid_padding) {
                    write_len = BLOCK_SIZE - pad_value;
                }
            }
        }
        
        // Write decrypted block
        if (fwrite(buffer, 1, write_len, out) != write_len) {
            fprintf(stderr, "Error writing to output file\n");
            return 0;
        }
    }
    
    printf("Decryption complete!\n");
    return 1;
}

int main(int argc, char *argv[]) {
    // Default parameters
    Operation op = OP_ENCRYPT;
    CipherMode mode = MODE_CBC;
    char *input_file = NULL;
    char *output_file = NULL;
    u4byte key[8] = {0};
    int key_bits = 256;
    int key_provided = 0;
    int iv_provided = 0;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        }
        else if (strcmp(argv[i], "-e") == 0 || strcmp(argv[i], "--encrypt") == 0) {
            op = OP_ENCRYPT;
        }
        else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--decrypt") == 0) {
            op = OP_DECRYPT;
        }
        else if (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--input") == 0) {
            if (++i < argc) {
                input_file = argv[i];
            } else {
                fprintf(stderr, "Error: -i requires an argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--output") == 0) {
            if (++i < argc) {
                output_file = argv[i];
            } else {
                fprintf(stderr, "Error: -o requires an argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-k") == 0 || strcmp(argv[i], "--key") == 0) {
            if (++i < argc) {
                if (!parse_hex_key(argv[i], key, &key_bits)) {
                    return 1;
                }
                key_provided = 1;
            } else {
                fprintf(stderr, "Error: -k requires an argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--password") == 0) {
            if (++i < argc) {
                password_to_key(argv[i], key, 8);
                key_bits = 256;
                key_provided = 1;
            } else {
                fprintf(stderr, "Error: -p requires an argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "-m") == 0 || strcmp(argv[i], "--mode") == 0) {
            if (++i < argc) {
                if (strcmp(argv[i], "ecb") == 0 || strcmp(argv[i], "ECB") == 0) {
                    mode = MODE_ECB;
                } else if (strcmp(argv[i], "cbc") == 0 || strcmp(argv[i], "CBC") == 0) {
                    mode = MODE_CBC;
                } else {
                    fprintf(stderr, "Error: Unknown mode '%s'\n", argv[i]);
                    return 1;
                }
            } else {
                fprintf(stderr, "Error: -m requires an argument\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--iv") == 0) {
            if (++i < argc) {
                if (strlen(argv[i]) != 32) {
                    fprintf(stderr, "Error: IV must be 32 hex characters\n");
                    return 1;
                }
                for (int j = 0; j < 4; j++) {
                    if (sscanf(argv[i] + j * 8, "%8lx", &iv[j]) != 1) {
                        fprintf(stderr, "Error: Invalid hex character in IV\n");
                        return 1;
                    }
                }
                iv_provided = 1;
            } else {
                fprintf(stderr, "Error: --iv requires an argument\n");
                return 1;
            }
        }
        else {
            fprintf(stderr, "Error: Unknown option '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    // Validate required parameters
    if (!input_file || !output_file) {
        fprintf(stderr, "Error: Input and output files are required\n");
        print_usage(argv[0]);
        return 1;
    }
    
    if (!key_provided) {
        fprintf(stderr, "Error: Key or password is required\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Generate IV if not provided and using CBC mode
    if (mode == MODE_CBC && !iv_provided && op == OP_ENCRYPT) {
        generate_random_iv();
    }
    
    // Open files
    FILE *in = fopen(input_file, "rb");
    if (!in) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input_file);
        return 1;
    }
    
    FILE *out = fopen(output_file, "wb");
    if (!out) {
        fprintf(stderr, "Error: Cannot open output file '%s'\n", output_file);
        fclose(in);
        return 1;
    }
    
    // Print operation info
    printf("\n");
    printf("═══════════════════════════════════════════════════════════════\n");
    printf("  Operation: %s\n", op == OP_ENCRYPT ? "ENCRYPT" : "DECRYPT");
    printf("  Mode:      %s\n", mode == MODE_ECB ? "ECB" : "CBC");
    printf("  Key size:  %d bits\n", key_bits);
    printf("  Input:     %s\n", input_file);
    printf("  Output:    %s\n", output_file);
    printf("═══════════════════════════════════════════════════════════════\n");
    printf("\n");
    
    // Perform operation
    int result;
    if (mode == MODE_ECB) {
        if (op == OP_ENCRYPT) {
            result = encrypt_file_ecb(in, out, key, key_bits);
        } else {
            result = decrypt_file_ecb(in, out, key, key_bits);
        }
    } else { // MODE_CBC
        if (op == OP_ENCRYPT) {
            result = encrypt_file_cbc(in, out, key, key_bits);
        } else {
            result = decrypt_file_cbc(in, out, key, key_bits);
        }
    }
    
    // Close files
    fclose(in);
    fclose(out);
    
    if (!result) {
        fprintf(stderr, "\nOperation failed!\n");
        return 1;
    }
    
    printf("\n");
    return 0;
}

