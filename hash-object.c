#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <openssl/sha.h>
#include <zlib.h>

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
        char  fileHeader[strlen(contentSizeString)+8];
        strcpy(fileHeader, "blob ");
        strcat(fileHeader, contentSizeString);
        int n=strlen(fileHeader);
        fileHeader[n]='\\';
        fileHeader[n+1]='0';
        fileHeader[n+2]='\0';
        //Constructing the blob file content as a string
        char fileContent[contentSizeInteger+1];
        fread(fileContent,contentSizeInteger,1,f);
        char blob[contentSizeInteger+strlen(contentSizeString)+9];
        strcpy(blob, fileHeader);
        strcat(blob, fileContent);
        fclose(f);
        //computing the sha1 hash of the blob
        unsigned char sha1_blob[SHA_DIGEST_LENGTH];
        char hex_hash[SHA_DIGEST_LENGTH * 2 + 1];
        SHA1((unsigned char *)blob, strlen(blob), sha1_blob);
        for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        sprintf(&hex_hash[i * 2], "%02x", sha1_blob[i]);
        }
        hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
        printf("%s",hex_hash);
        //Compressing the blob
        uLongf blobsize=strlen(blob)+1;
        uLongf compressedBlobsize=compressBound(blobsize);
        unsigned char * compressedBlob=(unsigned char *)malloc(compressedBlobsize);
        compress(compressedBlob, &compressedBlobsize, blob, blobsize);
        //Constructing the new file's path
        char newFilePath[100]=".mygit/objects/";
        int done=0;
        for (int i=0;i<40;i++){
          if (done==0 && i--==2){
          int n=strlen(newFilePath);
          newFilePath[n]='/';
          newFilePath[n+1]='\0';
          done=1;
          }
          int m=strlen(newFilePath);
          newFilePath[m]=hex_hash[i];
          newFilePath[m+1]='\0';
        }
        //Writing the new file
        FILE * f1=fopen(newFilePath,"wb");
        fwrite(compressedBlob,compressedBlobsize,1,f1);
        fclose(f1);
        if (f==NULL){
              fprintf(stderr,"Error : Could not create file.\n");
              return 1;
        }
        return 0;
}
#endif
