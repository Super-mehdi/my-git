#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "init.h"
#include "cat-file.h"
#include "hash-object.h"
#include "write-tree.h"
#include  "ls-tree.h"

int main(int argc, char *argv[]){
      setbuf(stdout, NULL);
      setbuf(stderr,NULL);
      if (argc <2) {
            fprintf(stderr,"invalid command, usage : mygit <command> [<args>]\n");
            return 1;
      }
      const char *command=argv[1];
      if (strcmp(command,"init")==0){
            init();
      }
      else if (strcmp(command,"cat-file")==0) {
            mygitCatFile(argv);
      }
      else if (strcmp(command,"hash-object")==0) {
            hashObject(argv);
      }
      else if (strcmp(command,"ls-tree")==0) {
            lsTree(argv);
      }
      else if (strcmp(command,"write-tree")){
            unsigned char * hash=(unsigned char *)malloc(SHA_DIGEST_LENGTH+1);
            char * current=".";
            long treeSize;
            unsigned char * treeContent;
            write_tree_helper1(current, hash, &treeSize,treeContent);
            writeTree(treeContent,  hash, treeSize);
            return 0;
      }
      else {
            fprintf(stderr,"command unknown\n");
            return 1;
      }
      return 0;
}
