#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <zlib.h>
#include <openssl/sha.h>
#include <dirent.h>

int build_path(char * father, char * son, char * result){
    snprintf(result, strlen(father)+strlen(son)+2, "%s/%s", father, son);
    fprintf(stderr,"Path built : %s\n",result);
    return 0;
}
void special_print(char * s, int n){
    for (int i=0;i<n;i++){
        fprintf(stderr,"%c",s[i]);
    }
    fprintf(stderr,"%c",'\n');
}
int create_blob(FILE * f, char * blob){
                    fseek(f,0,SEEK_END);
                    int contentSize=ftell(f);
                    rewind(f);
                    char blobHeader[20];
                    sprintf(blobHeader, "blob %d", contentSize);
                    blobHeader[strlen(blobHeader)] = '\0';  // Ensure null byte after size
                    //Constructing the blob file content as a string
                    char * fileContent = (char *)malloc(contentSize*sizeof(char));
                    if (fread(fileContent, 1, contentSize, f) != contentSize) {
                        fprintf(stderr, "Error: Could not read the file content.\n");
                        return 1;
                    }
                    blob = (char *)malloc((contentSize + strlen(blobHeader) + 3)*sizeof(char));
                    memcpy(blob, blobHeader, strlen(blobHeader) + 1);  // Copy header including '\0'
                    memcpy(blob + strlen(blobHeader) + 1, fileContent, contentSize);
                    blob[contentSize + strlen(blobHeader)+1] ='\0'; // Null-terminate
                    special_print(blob, contentSize + strlen(blobHeader)+1);
                    free(fileContent);
                    return contentSize + strlen(blobHeader)+1;
} 
int compute_hex_hash(unsigned char * hex_hash,unsigned char * hash){
        for (int j = 0; j < SHA_DIGEST_LENGTH; j++) {
                  sprintf(&hex_hash[j * 2], "%02x", hash[j]);
            }
        hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
        return 0;
}
int main(void){
    FILE * f=fopen("test.txt","rb");
    char * blob;
    int n=create_blob(f, blob);
    fclose(f);
    unsigned char * hash;
    SHA1((unsigned char *)blob,n,hash);
    unsigned char * hex_hash;
    compute_hex_hash(hex_hash,hash);
    printf("%s\n",hash);
    printf("%s\n",hex_hash);
    return 0;
}