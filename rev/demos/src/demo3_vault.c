// Demo 3: Multi-Stage Vault (Final Challenge)
// Workshop: Intro to Reverse Engineering with Ghidra
// Goal: Students must reverse three stages: string comparison, arithmetic check, and array lookup
// Compile: gcc -o vault vault.c -no-pie -fno-stack-protector

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Stage 1: Simple string check (warm-up)
int stage1_check(const char *input) {
    return strcmp(input, "open sesame") == 0;
}

// Stage 2: Arithmetic check - the number must satisfy a condition
// Answer: input * 7 + 3 == 346  =>  input == 49
int stage2_check(int number) {
    int result = number * 7 + 3;
    if (result == 346) {
        return 1;
    }
    return 0;
}

// Stage 3: Lookup table check
// Each char of input is used as index into table, result must match expected
static const char lookup_table[] = "ZYXWVUTSRQPONMLKJIHGFEDCBA";
static const char expected[] = "LHHVX";  // Maps to: OSSEC via reverse lookup

int stage3_check(const char *input) {
    if (strlen(input) != 5) return 0;

    for (int i = 0; i < 5; i++) {
        // Convert input char to table index
        int idx = input[i] - 'A';
        if (idx < 0 || idx >= 26) return 0;

        if (lookup_table[idx] != expected[i]) {
            return 0;
        }
    }
    return 1;
}

void print_vault_banner(void) {
    printf("╔══════════════════════════════════════════╗\n");
    printf("║      OSSEC Triple-Lock Vault v3.0        ║\n");
    printf("║      Three stages. One flag.             ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");
}

int main(void) {
    char buf[128];

    print_vault_banner();

    // Stage 1
    printf("=== STAGE 1: The Passphrase ===\n");
    printf("Enter the magic words: ");
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 1;
    buf[strcspn(buf, "\n")] = 0;

    if (!stage1_check(buf)) {
        printf("[-] Stage 1 failed. The magic words are wrong.\n");
        return 1;
    }
    printf("[+] Stage 1 passed!\n\n");

    // Stage 2
    printf("=== STAGE 2: The Number ===\n");
    printf("Enter the secret number: ");
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 1;
    int num = atoi(buf);

    if (!stage2_check(num)) {
        printf("[-] Stage 2 failed. Wrong number.\n");
        return 1;
    }
    printf("[+] Stage 2 passed!\n\n");

    // Stage 3
    printf("=== STAGE 3: The Code ===\n");
    printf("Enter the 5-letter code (uppercase): ");
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 1;
    buf[strcspn(buf, "\n")] = 0;

    if (!stage3_check(buf)) {
        printf("[-] Stage 3 failed. Wrong code.\n");
        return 1;
    }
    printf("[+] Stage 3 passed!\n\n");

    printf("╔══════════════════════════════════════════╗\n");
    printf("║   ALL STAGES CLEARED!                    ║\n");
    printf("║   Flag: OSSEC{r3v_3ng_pr0_gh1dra_2026}  ║\n");
    printf("╚══════════════════════════════════════════╝\n");

    return 0;
}
