// vault.c - OSSEC RE workshop: "bypass the if statement dynamically"
// The access code is random at every run, so you can't guess it.
// Goal: make the program take the success branch using a debugger.

#include <stdio.h>
#include <stdlib.h>

static unsigned char enc[] = {
    0x6a, 0x08, 0x0f, 0x18, 0x1d, 0x24, 0x04, 0x18, 0x0c, 0x57,
    0x09, 0x54, 0x05, 0x38, 0x0a, 0x1b, 0x5e, 0x05, 0x0f, 0x05,
    0x31, 0x09, 0x1c, 0x40, 0x02, 0x03, 0x47, 0x11, 0x0b
};

static void unlock_vault(void) {
    char flag[sizeof enc + 1];
    for (size_t i = 0; i < sizeof enc; i++)
        flag[i] = enc[i] ^ (unsigned char)(0x5A + i);
    flag[sizeof enc] = '\0';
    printf("Access granted! Flag: %s\n", flag);
}

static unsigned int get_secret(void) {
    unsigned int secret = 0;
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f || fread(&secret, sizeof secret, 1, f) != 1) {
        puts("Error: cannot read /dev/urandom");
        exit(1);
    }
    fclose(f);
    return secret;
}

int main(void) {
    unsigned int secret = get_secret();
    unsigned int code;

    puts("=== OSSEC Vault ===");
    printf("Enter the access code: ");
    if (scanf("%u", &code) != 1) {
        puts("Invalid input.");
        return 1;
    }

    if (code == secret) {
        unlock_vault();
    } else {
        puts("Access denied.");
    }
    return 0;
}