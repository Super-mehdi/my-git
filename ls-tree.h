#include <stdio.h>
#include <string.h>
#include <zlib.h>
#include <stdlib.h>

#ifndef LSTREE
#define LSTREE

int lsTree(char * argv[]){
      //Verifying if the entry is valid
      char * option = argv[2];
        if (strcmp(option,"--name-only")){
                fprintf(stderr,"Invalid option.\n");
                return 1;
        }
      char * treeHash=argv[3];
      if (strlen(treeHash)!=40){
          fprintf(stderr, "Invalid tree hash : Must contain 40 characters.\n");
          return 1;
      }
      //Constructing the path of the tree object
      char treePath[100];
      sprintf(treePath, ".git/objects/%.2s/%.38s",treeHash, treeHash+2);
      //Reading then decompressing the file content
      FILE * f0=fopen(treePath,"rb");
      fseek(f0,0,SEEK_END);
      long compressedDataSize=ftell(f0);
      rewind(f0);
      unsigned char * compressedData=(unsigned char*)malloc(compressedDataSize);
      fread(compressedData,compressedDataSize,1,f0);
      fclose(f0);
      uLongf decompressedDataSize=5*compressedDataSize;
      unsigned char * decompressedData=(unsigned char *) malloc(decompressedDataSize);
      if (decompressedData == NULL){
          fprintf(stderr,"Memory allocation failed !\n");
          return 1;
      }
      int DecompressionResult = uncompress(decompressedData, &decompressedDataSize, compressedData, compressedDataSize);
      free(compressedData);
      if (DecompressionResult != Z_OK){
          fprintf(stderr,"Object decompression failed!\n");
          return 1;
      }
      //Real size
      /*int nullPositions[100];
      int nullCounter=0;
      int decompressedDataRealSize=strlen(decompressedData);
      for (int c=0;c<decompressedDataSize;c++){
            if (decompressedData[c]=='\0'){
                  nullPositions[nullCounter]=c;
                  nullCounter++;
            }
      }
      for (int x=0;x<nullCounter;x++){
            decompressedDataRealSize+=strlen(decompressedData+nullPositions[x]+1);
      }*/
      //Storing names
      char  names[100][100];
      int i=0,n=decompressedDataSize,first=1;
      /*for (int j=0; j<n; j++){
            if (first == 1 && decompressedData[j]=='\0'){
                  strcpy(names[i],decompressedData+7);
                  first=0;
                  i++;
                  continue;
            }
            if (decompressedData[j]=='\0'){
                  strcpy(names[i],decompressedData+27+j);
                  i++;
            }
      }*/
      for (int j=0;j<n;j++){
            if (decompressedData[j]==' ' && first==0){
                  strcpy(names[i],decompressedData+j+1);
                  //printf("%s\n",names[i]);
                  i++;
            }
             else if (decompressedData[j]==' ' && first==1) {
                  first=0;
            }
      }
      for (int k=0;k<i-1;k++){
            char tmp[100];
            if (strcmp(names[k],names[k+1])>0){
                  strcpy(tmp,names[k+1]);
                  strcpy(names[k+1],names[k]);
                  strcpy(names[k],tmp);
            }
      }
      for (int k=0;k<i;k++){
            printf("%s\n",names[k]);
      }
      return 0;
}


#endif
