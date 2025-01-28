#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <openssl/sha.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef WRITETREE
#define WRITETREE

int get_git_mode(const char *path) {
    struct stat st;

    // Get file status using stat()
    if (stat(path, &st) == -1) {
        perror("stat");
        return -1;
    }

    // Check if it's a regular file
    if (S_ISREG(st.st_mode)) {
        // Check if it's executable (based on the current user's permission)
        if (st.st_mode & S_IXUSR) {
            return 0100755; // Executable file
        } else {
            return 0100644; // Regular file
        }
    }

    // Check if it's a directory
    if (S_ISDIR(st.st_mode)) {
        return 040000; // Directory
    }

    // Check if it's a symbolic link
    if (S_ISLNK(st.st_mode)) {
        return 0120000; // Symlink
    }

    // If it's something else (e.g., character device, block device), handle accordingly
    return -1; // Invalid type
}

long get_directory_size_from_dir(const char *dir_path) {
    long total_size = 0;
    struct dirent *entry;
    struct stat statbuf;
    char full_path[4096]; // Increase buffer size for deeper directory structures

    // Open the directory
    DIR *dir = opendir(dir_path);
    if (dir == NULL) {
        perror("opendir");
        return -1; // Indicate error
    }

    // Read all entries in the directory
    while ((entry = readdir(dir)) != NULL) {
        // Skip the special entries '.' and '..'
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        // Construct the full path of the entry
        snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);

        // Get file or directory information
        if (stat(full_path, &statbuf) == -1) {
            perror("stat");
            continue;
        }

        if (S_ISDIR(statbuf.st_mode)) {
            // If it's a directory, recursively calculate its size
            long dir_size = get_directory_size_from_dir(full_path);
            if (dir_size != -1) {
                total_size += dir_size;
            }
        } else if (S_ISREG(statbuf.st_mode)) {
            // If it's a file, add its size
            total_size += statbuf.st_size;
        }
    }

    closedir(dir); // Close the directory
    return total_size;
}
void sha1_of_concatenated_strings(const char *strings[], int num_strings, unsigned char *hash ) {
    SHA1_CTX sha1_ctx;

    SHA1_Init(&sha1_ctx);

    for (int i = 0; i < num_strings; i++) {
        SHA1_Update(&sha1_ctx, strings[i], strlen(strings[i]));
    }

    SHA1_Final(hash, &sha1_ctx);

    /*printf("SHA1 hash of concatenated strings: ");
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");*/
}

int writeTree(const char * currentDirectory, unsigned char hash[]){
      //Open current working directory
      DIR * wd=opendir(currentDirector);
      if (wd == NULL){
            printf(stderr,"Error : could not open current working directory.\n");
            return 0;
      }
      //Construct tree object header
      char tree[100][100];
      sprintf(tree[0],"tree %d", get_directory_size_from_dir(wd));
      int i=1;
      struct dirent * entry;
      while (entry=readdir(wd)!=NULL){
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 || strcmp(entry->d_name,".mygit")==0){
                  continue;
            }
            else if (entry->d_type==DT_REG){
                    FILE * f=fopen(entry->d_name,"rb");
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
                    fclose(f);
                    unsigned char sha1_blob[SHA_DIGEST_LENGTH];
                    SHA1((unsigned char *)blob, strlen(blob), sha1_blob);
                    char * path=(char *) malloc(strlen(entry->d_name)+3);
                    sprintf(path,"./%s",entry->d_name);
                    sprintf(tree[i],"%d %s\0%s",get_git_mode(path),entry->d_name,sha1_blob);
                    i++;
            }
            else if (entry->d_type==DT_DIR){
                    char * subdirectory=(char *) malloc(strlen(d_name)+3);
                    if (subdirectory == NULL){
                          printf(stderr,"Error : could not allocate memory.\n");
                          return 0;
                    }
                    sprintf(subdirectory,"./%s",d_name);
                    unsigned char hashD[41];
                    writeTree(subdirectory,hashD);
                    sprintf(tree[i],"%d %s\0%s",get_git_mode(subdirectory),entry->d_name,hash);
                    i++;
            }
      }
      closedir(wd);
      hash=(unsigned char *)malloc((SHA_DIGEST_LENGTH )*sizeof(unsigned char));
      sha1_of_concatenated_strings(tree, i,hash );
      char hex_hash[SHA_DIGEST_LENGTH * 2 + 1];
      for (int j = 0; j < SHA_DIGEST_LENGTH; j++) {
            sprintf(&hex_hash[j * 2], "%02x", hash[j]);
      }
      hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
      printf("%s",hex_hash);
      uLongf treesize=i+1;
      uLongf compressedTreesize=compressBound(treesize);
      unsigned char * compressedTree=(unsigned char *)malloc(compressedTreesize);
      compress(compressedTree, &compressedTreesize, tree, treeSize);
      //Constructing the new file's path
      char newFilePath[100]=".mygit/objects/";
      sprintf(newFilePath,".mygit/objects/%.2s/%.38s",hex_hash,hex_hash+2);
      //Writing the new file
      FILE * f1=fopen(newFilePath,"wb");
      fwrite(compressedTree,compressedTreesize,1,f1);
      fclose(f1);
      if (f1==NULL){
              fprintf(stderr,"Error : Could not create file.\n");
              return 1;
        }
      return 0;
}



#endif
