#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#ifndef INIT_H
#define INIT_H


int init(void){
      if ((mkdir(".mygit",0755)==-1) || (mkdir(".mygit/objects",0755)==-1) || (mkdir(".mygit/refs",0755)==-1)){
                  fprintf(stderr,"Failed to create directories : %s\n",strerror(errno));
                  return 1;
            }
            FILE * headFile=fopen(".mygit/HEAD","w");
            if (headFile==NULL){
                  fprintf(stderr,"Failed to create HEAD file : %s\n", strerror(errno));
            }
            fprintf(headFile,"ref : refs/heads/main\n");
            fclose(headFile);
            printf("Initialized mygit directory successfully.\n");
      return 0;
}

#endif
