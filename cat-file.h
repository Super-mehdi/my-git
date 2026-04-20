#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <zlib.h>
#include <stdlib.h>

#ifndef CATFILE_H
#define CATFILE_H


int mygitCatFile(char * argv[]){
    char option = argv[2][1];
    if (option != 'p'){
          fprintf(stderr,"Invalid option.\n");
          return 1;
    }
    char * objectName=argv[3];
    if (strlen(objectName)!=40){
          fprintf(stderr, "Invalid object name : Must contain 40 characters.\n");
          return 1;
    }
    for (int i=0; i<40; i++){
          if (!isxdigit(objectName[i])){
                fprintf(stderr, "Invalid object name : Must contain only hexadecimal digits.\n");
                return 1;
          }
    }
    char objectPath[100]=".mygit/objects/";
    int done=0;
    for (int i=0;i<40;i++){
          if (done==0 && i==2){
          int n=strlen(objectPath);
          objectPath[n]='/';
          objectPath[n+1]='\0';
          done=1;
          i--;
          }
          else {
          int m=strlen(objectPath);
          objectPath[m]=objectName[i];
          objectPath[m+1]='\0';}
    }
    FILE * object=fopen(objectPath,"rb");
    if (object == NULL){
          fprintf(stderr,"Could not open object file : %s\n",strerror(errno));
          return 1;
    }
    unsigned char * objectData;
    fseek(object,0,SEEK_END);
    long object_size = ftell(object);
    rewind(object);
    objectData = (unsigned char*)malloc(object_size);
    fread(objectData, 1, object_size, object);
    fclose(object);
    unsigned char * decompressedObjectData;
    uLongf decompressedDataSize=1024;
    decompressedObjectData=(unsigned char *) malloc(decompressedDataSize);
    if (decompressedObjectData == NULL){
          fprintf(stderr,"Memory allocation failed !\n");
          return 1;
    }
    int DecompressionResult = uncompress(decompressedObjectData, &decompressedDataSize, objectData, object_size);
    free(objectData);
    if (DecompressionResult != Z_OK){
          fprintf(stderr,"Object decompression failed!\n");
          return 1;
    }
    int found =0;
    for (int i=0; i<decompressedDataSize;i++){
          if (found==0){
                if (decompressedObjectData[i]=='\0'){
                      found=1;
                }
          }
          else {
                putchar(decompressedObjectData[i]);
          }
    }
    free(decompressedObjectData);
    return 0;
}
#endif 
