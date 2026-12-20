// Demo 2: License Key Validator
// Workshop: Intro to Reverse Engineering with Ghidra
// Goal: Students trace control flow, understand XOR encoding, and recover the key algorithm
// Compile: gcc -o license_check license_check.c -no-pie -fno-stack-protector

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define KEY_LEN 15
#define XOR_KEY 0x42

// Encoded expected key (XOR'd with 0x42)
// Real key: "OSSEC-REV-WKSHP"
static unsigned char encoded_key[KEY_LEN] = {
    0x0D, 0x11, 0x11, 0x07, 0x01, 0x6F, 0x10, 0x07,
    0x14, 0x6F, 0x15, 0x09, 0x11, 0x0A, 0x12
};

// Hint function - students will find this in the symbol table
void debug_hint(void) {
    printf("Hint: The key is XOR encoded. Look at 0x42...\n");
}

int check_format(const char *key) {
    // Key must be exactly KEY_LEN characters
    if (strlen(key) != KEY_LEN) {
        return 0;
    }

    // Must have dashes at positions 5 and 9
    if (key[5] != '-' || key[9] != '-') {
        return 0;
    }

    return 1;
}

int validate_key(const char *key) {
    if (!check_format(key)) {
        return -1;  // Format error
    }

    for (int i = 0; i < KEY_LEN; i++) {
        unsigned char decoded = encoded_key[i] ^ XOR_KEY;
        if ((unsigned char)key[i] != decoded) {
            return 0;  // Wrong key
        }
    }

    return 1;  // Valid
}

void print_banner(void) {
    printf("╔══════════════════════════════════════╗\n");
    printf("║   OSSEC CrackMe v2.0 - License      ║\n");
    printf("║   Format: XXXXX-XXX-XXXXX            ║\n");
    printf("╚══════════════════════════════════════╝\n");
}

int main(int argc, char *argv[]) {
    char input[64];

    print_banner();
    printf("Enter license key: ");

    if (fgets(input, sizeof(input), stdin) == NULL) {
        return 1;
    }
    input[strcspn(input, "\n")] = 0;

    int result = validate_key(input);

    switch (result) {
        case 1:
            printf("\n[+] Valid license key!\n");
            printf("[+] Flag: OSSEC{x0r_d3c0d1ng_m4st3r}\n");
            break;
        case 0:
            printf("\n[-] Invalid license key.\n");
            break;
        case -1:
            printf("\n[-] Invalid format. Expected: XXXXX-XXX-XXXXX (%d chars)\n", KEY_LEN);
            break;
    }

    return 0;
}
