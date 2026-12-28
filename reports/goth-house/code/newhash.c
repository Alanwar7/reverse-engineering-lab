#include <stdio.h>
#include <openssl/sha.h>

int main(void) {
    const char a[] = "abcdefghijklmnopqrstuvwxyz";
    unsigned char out[SHA256_DIGEST_LENGTH];
    unsigned char b[6];

    for (int i = 0; i < 26; i++) {
        for (int j = 0; j < 6; j++) {
            b[j] = (unsigned char)(a[i] + j);
        }

        SHA256(b, sizeof(b), out);

        printf("%c  =  ", a[i]);
        for (int k = 0; k < SHA256_DIGEST_LENGTH; k++) {
            printf("%02x", out[k]);
        }
        printf("\n");
    }

    return 0;
}
