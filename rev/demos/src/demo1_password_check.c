// Demo 1: Simple Password Checker
// Workshop: Intro to Reverse Engineering with Ghidra
// Goal: Students find the hardcoded password using Ghidra's string search and decompiler
// Compile: gcc -o password_check password_check.c -no-pie -fno-stack-protector

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// This function is intentionally simple for RE beginners
int verify_password(const char *input) {
    const char secret[] = "OSSEC_R3v_2026!";

    if (strlen(input) != strlen(secret)) {
        return 0;
    }

    for (int i = 0; i < strlen(secret); i++) {
        if (input[i] != secret[i]) {
            return 0;
        }
    }
    return 1;
}

void access_granted(void) {
    printf("\n[+] ACCESS GRANTED!\n");
    printf("[+] Welcome to the secret area.\n");
    printf("[+] Flag: OSSEC{gh1dr4_str1ngs_ftw}\n\n");
}

void access_denied(void) {
    printf("\n[-] ACCESS DENIED!\n");
    printf("[-] Wrong password. Try harder.\n\n");
}

int main(int argc, char *argv[]) {
    char buffer[64];

    printf("====================================\n");
    printf("   OSSEC Secret Vault v1.0\n");
    printf("====================================\n");
    printf("Enter password: ");

    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 1;
    }

    // Strip newline
    buffer[strcspn(buffer, "\n")] = 0;

    if (verify_password(buffer)) {
        access_granted();
    } else {
        access_denied();
    }

    return 0;
}
