#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <openssl/sha.h>
#include <zlib.h>
#include <sys/stat.h>
#include <errno.h>

#ifndef HASHOBJECT
#define HASHOBJECT

int hashObject(char * argv[]){
        //Verifying if the option entered by the user is the same as the option implemented
        char option = argv[2][1];
        if (option != 'w'){
                fprintf(stderr,"Invalid option.\n");
                return 1;
        }
        //Verifying if the name of the file is passed as argument
        if (*argv[3]=='\0'){
                fprintf(stderr,"Argument missing.\n");
                return 1;
        }
        //Storing the name of the file as a string
        char * fileName=malloc(strlen(argv[3])+1);
        if (fileName==NULL){
              fprintf(stderr,"Error : Memory allocation failed.\n");
              return 1;
        }
        strcpy(fileName,argv[3]);
        //Opening the file
        FILE * f=fopen(fileName,"rb");
        if (f==NULL){
              fprintf(stderr,"Error : Could not open file.\n");
              return 1;
        }
        //Calculating the size of the file in bytes
        char   contentSizeString[20];
        fseek(f,0,SEEK_END);
        int contentSizeInteger=ftell(f);
        rewind(f);
        //Casting the size of the file from int to string
        sprintf(contentSizeString,"%d",contentSizeInteger);
        //Constructing the header of the blob 
        // Constructing the header of the blob with correct null termination
        char fileHeader[strlen(contentSizeString) + 6];  // "blob " + size + '\0'
        sprintf(fileHeader, "blob %s", contentSizeString);
        fileHeader[strlen(fileHeader)] = '\0';  // Ensure null byte after size
        //fileHeader[n+2] = '\0';
        //Constructing the blob file content as a string
        char *fileContent = malloc(contentSizeInteger);
        if (fread(fileContent, 1, contentSizeInteger, f) != contentSizeInteger) {
        fprintf(stderr, "Error: Could not read the file content.\n");
        return 1;
        }
        char *blob = malloc(contentSizeInteger + strlen(fileHeader) + 3);
        memcpy(blob, fileHeader, strlen(fileHeader) + 1);  // Copy header including '\0'
        memcpy(blob + strlen(fileHeader) + 1, fileContent, contentSizeInteger);
        blob[contentSizeInteger + strlen(fileHeader)+1] ='\0'; // Null-terminate
        //printf("%s",blob);
        fclose(f);
        //computing the sha1 hash of the blob
        unsigned char sha1_blob[SHA_DIGEST_LENGTH];
        char hex_hash[SHA_DIGEST_LENGTH * 2 + 1];
        SHA1((unsigned char *)blob, strlen(fileHeader) + contentSizeInteger+1, sha1_blob);
        for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        sprintf(&hex_hash[i * 2], "%02x", sha1_blob[i]);
        }
        hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
        printf("%s\n",hex_hash);
        //Compressing the blob
        uLongf blobsize = strlen(fileHeader) + contentSizeInteger+1;
        uLongf compressedBlobsize=compressBound(blobsize);
        unsigned char * compressedBlob=(unsigned char *)malloc(compressedBlobsize);
        compress(compressedBlob, &compressedBlobsize, blob, blobsize);
        //Constructing the new file's path
        char newFilePath[100]=".mygit/objects/";
        snprintf(newFilePath, sizeof(newFilePath), ".mygit/objects/%.2s/%.38s", hex_hash, hex_hash + 2);
        //Making the new sub-directory
        char newDirectory[50];
        snprintf(newDirectory, sizeof(newDirectory), ".mygit/objects/%.2s/", hex_hash);
        //printf("%s",newDirectory);
        if (mkdir(newDirectory,0755)==-1){
                  fprintf(stderr,"Failed to create directory : %s\n",strerror(errno));
                  return 1;
        }
        //Writing the new file
        FILE * f1=fopen(newFilePath,"wb");
        if (f1==NULL){
              fprintf(stderr,"Error : Could not create file.\n");
              return 1;
        }
        fwrite(compressedBlob,compressedBlobsize,1,f1);
        fclose(f1);
        free(fileName);
        free(fileContent);
        free(blob);
        free(compressedBlob);
        return 0;
}
#endif
