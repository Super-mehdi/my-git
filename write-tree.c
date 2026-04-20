#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <openssl/sha.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <zlib.h>

//#ifndef WRITETREE
//#define WRITETREE

int get_mode(const char *path) {
    struct stat st;

    // Get file status using stat()
    if (stat(path, &st) == -1) {
        perror("stat");
        fprintf(stderr, "Error: Failed to get status for path: %s\n", path);
        return 1;
    }

    // Check if it's a regular file
    if (S_ISREG(st.st_mode)) {
        fprintf(stderr, "Debug: %s is a regular file.\n", path);
        // Check if it's executable (based on the current user's permission)
        if (st.st_mode & S_IXUSR) {
            fprintf(stderr, "Debug: %s is executable.\n", path);
            return 0100755; // Executable file
        } else {
            fprintf(stderr, "Debug: %s is a non-executable regular file.\n", path);
            return 0100644; // Regular file
        }
    }

    // Check if it's a directory
    if (S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Debug: %s is a directory.\n", path);
        return 040000; // Directory
    }

    // Check if it's a symbolic link
    if (S_ISLNK(st.st_mode)) {
        fprintf(stderr, "Debug: %s is a symbolic link.\n", path);
        return 0120000; // Symlink
    }

    // If it's something else (e.g., character device, block device), handle accordingly
    fprintf(stderr, "Debug: %s is an unsupported file type.\n", path);
    return 1; // Invalid type
}

void special_print(char *s, int n) {
    fprintf(stderr, "Debug: Printing special string (length %d): ", n);
    for (int i = 0; i < n; i++) {
        fprintf(stderr, "%c", s[i]);
    }
    fprintf(stderr, "\n");
}

int create_blob(FILE *f, char **blob) {
    fseek(f, 0, SEEK_END);
    int contentSize = ftell(f);
    rewind(f);
    fprintf(stderr, "Debug: File content size: %d\n", contentSize);
    char blobHeader[20];
    sprintf(blobHeader, "blob %d", contentSize);
    fprintf(stderr, "Debug: Blob header: %s\n", blobHeader);

    // Constructing the blob file content as a string
    char *fileContent = (char *)malloc(contentSize * sizeof(char));
    if (fileContent==NULL){
        fprintf(stderr,"Memory could not be allocated to read file's content.\n");
        return -1;
    }
    if (fread(fileContent, 1, contentSize, f) != contentSize) {
        fprintf(stderr, "Error: Could not read the file's content.\n");
        free(fileContent);
        return -1;
    }
    *blob = (char *)malloc((contentSize + strlen(blobHeader) + 3) * sizeof(char));
    if (*blob==NULL){
        fprintf(stderr,"Memory could not be allocated to create the blob object.\n");
        free(*blob);
        return -1;
    }
    memcpy(*blob, blobHeader, strlen(blobHeader) + 1);  // Copy header including '\0'
    memcpy(*blob + strlen(blobHeader) + 1, fileContent, contentSize);
    (*blob)[contentSize + strlen(blobHeader) + 1] = '\0'; // Null-terminate
    //special_print(*blob, contentSize + strlen(blobHeader) + 1);
    free(fileContent);
    return contentSize + strlen(blobHeader) + 1;
}

int compute_hex_hash(unsigned char *hex_hash, unsigned char *hash) {
    for (int j = 0; j < SHA_DIGEST_LENGTH; j++) {
        sprintf((char *)&hex_hash[j * 2], "%02x", hash[j]);
    }
    hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
    fprintf(stderr, "Debug: Computed hex hash: %s\n", hex_hash);
    return 0;
}
int build_path(char *father, char *son, char *result) {
    snprintf(result, strlen(father) + strlen(son) + 2, "%s/%s", father, son);
    fprintf(stderr, "Debug: Path built: %s\n", result);
    return 0;
}

int write_tree_recursive(char * currentDirectory, char * finalTree, unsigned char * treeHash){
    fprintf(stderr, "Debug: Entering write_tree_helper1 for directory: %s\n", currentDirectory);

    // Open current working directory
    DIR *wd = opendir(currentDirectory);
    if (wd == NULL) {
        fprintf(stderr, "Error: Could not open current working directory: %s.\n", strerror(errno));
        return -1;
    }
    char *tree = (char *)malloc(10);
    if (tree == NULL) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        closedir(wd);
        return 1;
    }
    int size = 0;
    char goingIn[100];
    struct dirent *entry;//Store information about the directory's components

    while ((entry = readdir(wd)) != NULL) {
        //Avoid infinite loops and unnecessary calculations
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 || strcmp(entry->d_name, ".mygit") == 0) {
            fprintf(stderr, "Debug: Skipping entry: %s\n", entry->d_name);
            continue;
        //Process the file entry
        } else if (entry->d_type == DT_REG) {
            fprintf(stderr, "Debug: Processing regular file: %s\n", entry->d_name);
            char *entryPath = (char *)malloc(strlen(currentDirectory) + strlen(entry->d_name) + 2); // Add space for '/' and '\0'
            build_path(currentDirectory, entry->d_name, entryPath);
            FILE *f = fopen(entryPath, "rb");
            if (f == NULL) {
                fprintf(stderr, "Error: Could not open file: %s\n", strerror(errno));
                return -1;
            }
            char *blob=NULL;
            int blobSize = create_blob(f, &blob);
            fclose(f);
            unsigned char sha1_blob[SHA_DIGEST_LENGTH];
            SHA1((unsigned char *)blob, blobSize, sha1_blob);
            char *path = (char *)malloc(strlen(entry->d_name) + 3);
            build_path(currentDirectory, entry->d_name, path);
            sprintf(goingIn, "%d %s", get_mode(path), entry->d_name);
            char *new_tree =(char *) realloc(tree, size + strlen(goingIn) + 20 + 1);
            if (new_tree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                free(tree); // Free the original memory to avoid leaks
                return -1;
            }
            tree = new_tree; // Update the pointer to the new memory block
            memcpy(tree, goingIn, strlen(goingIn) + 1);  // Copy header including '\0'
            memcpy(tree + strlen(goingIn) + 1, (char *)sha1_blob, SHA_DIGEST_LENGTH);
            size += strlen(goingIn) + SHA_DIGEST_LENGTH ;
            } else if (entry->d_type == DT_DIR) {
            fprintf(stderr, "Debug: Processing directory: %s\n", entry->d_name);
            char *subdirectory = (char *)malloc(strlen(entry->d_name) + 3);
            if (subdirectory == NULL) {
                fprintf(stderr, "Error: Could not allocate memory: %s.\n", strerror(errno));
                return -1;
            }
            build_path(currentDirectory, entry->d_name, subdirectory);
            unsigned char hashD[41];
            char *subTree = (char *)malloc(10);
            if (subTree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                closedir(wd);
                return -1;
            }
            int n=write_tree_recursive(subdirectory, subTree,hashD);
            sprintf(goingIn, "%d %s", get_mode(subdirectory), entry->d_name);
            char *new_tree = (char *)realloc(tree, size + strlen(goingIn) + 40 + 1);
            if (new_tree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                free(tree); // Free the original memory to avoid leaks
                return 1;
            }
            tree = new_tree;
            memcpy(tree, goingIn, strlen(goingIn) + 1);  // Copy header including '\0'
            memcpy(tree + strlen(goingIn) + 1, (char *)hashD, SHA_DIGEST_LENGTH);
            size += strlen(goingIn) + 40 + 1;
        }
    }
        char * sizeString = (char *)malloc(20);
        sprintf(sizeString, "%d", size);
        char * treeHeader=(char *) malloc(30);
        sprintf(treeHeader, "tree %d", size);
        size+=strlen(sizeString)+6;
        char *new_final_tree =(char *) realloc(finalTree, size +1);
        if (new_final_tree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                free(tree); // Free the original memory to avoid leaks
                return -1;
            }
        finalTree = new_final_tree; 
        memcpy(finalTree, treeHeader, strlen(treeHeader) + 1);  // Copy header including '\0'
        memcpy(finalTree + strlen(treeHeader) +1, tree, size);
        SHA1((unsigned char *)finalTree,size,treeHash);
        fprintf(stderr, "Debug: Exiting write_tree_helper1 for directory: %s\n", currentDirectory);
        return size;
}
int write_tree_helper(unsigned char * treeString, unsigned char * hash, int size ){
    char hex_hash[SHA_DIGEST_LENGTH * 2 + 1];
    compute_hex_hash((unsigned char *)hex_hash, hash);
    printf("%s\n", hex_hash);
    uLongf compressedTreesize = compressBound(size);
    unsigned char *compressedTree = (unsigned char *)malloc(compressedTreesize);
    compress(compressedTree, &compressedTreesize, treeString, size);
    // Constructing the new file's path
    char newFilePath[100] = ".mygit/objects/";
    char newDirectory[20];
    sprintf(newDirectory, "%s/%.2s", newFilePath, hex_hash);
    if (mkdir(newDirectory, 0777) == 0) {
        fprintf(stderr, "Debug: Directory created successfully: %s\n", newDirectory);
    } else {
        perror("mkdir failed");
    }
    sprintf(newFilePath, "%s/%.38s", newDirectory, hex_hash + 2);
    fprintf(stderr, "Debug: New file path: %s\n", newFilePath);
    // Writing the new file
    FILE *f1 = fopen(newFilePath, "wb");
    if (f1 == NULL) {
        fprintf(stderr, "Error: Could not create file.\n");
        return 1;
    }
    fwrite(compressedTree, compressedTreesize, 1, f1);
    fclose(f1);
    fprintf(stderr, "Debug: Exiting writeTree function.\n");
    return 0;
}

int write_tree(void){
    char * currentDirectory=".";
    char * finalTree=(char *) malloc(10);
    unsigned char * treeHash;
    int size=write_tree_recursive(currentDirectory, finalTree, treeHash);
    write_tree_helper((unsigned char *) finalTree, treeHash, size );
    return 0;
}








































































































/*int build_path(char *father, char *son, char *result) {
    snprintf(result, strlen(father) + strlen(son) + 2, "%s/%s", father, son);
    fprintf(stderr, "Debug: Path built: %s\n", result);
    return 0;
}

void special_print(char *s, int n) {
    fprintf(stderr, "Debug: Printing special string (length %d): ", n);
    for (int i = 0; i < n; i++) {
        fprintf(stderr, "%c", s[i]);
    }
    fprintf(stderr, "\n");
}

int create_blob(FILE *f, char *blob) {
    fseek(f, 0, SEEK_END);
    int contentSize = ftell(f);
    rewind(f);
    fprintf(stderr, "Debug: File content size: %d\n", contentSize);

    char blobHeader[20];
    sprintf(blobHeader, "blob %d", contentSize);
    blobHeader[strlen(blobHeader)] = '\0';  // Ensure null byte after size
    fprintf(stderr, "Debug: Blob header: %s\n", blobHeader);

    // Constructing the blob file content as a string
    char *fileContent = (char *)malloc(contentSize * sizeof(char));
    if (fread(fileContent, 1, contentSize, f) != contentSize) {
        fprintf(stderr, "Error: Could not read the file content.\n");
        return -1;
    }

    blob = (char *)malloc((contentSize + strlen(blobHeader) + 3) * sizeof(char));
    memcpy(blob, blobHeader, strlen(blobHeader) + 1);  // Copy header including '\0'
    memcpy(blob + strlen(blobHeader) + 1, fileContent, contentSize);
    blob[contentSize + strlen(blobHeader) + 1] = '\0'; // Null-terminate
    special_print(blob, contentSize + strlen(blobHeader) + 1);
    free(fileContent);
    return contentSize + strlen(blobHeader) + 1;
}

int compute_hex_hash(unsigned char *hex_hash, unsigned char *hash) {
    for (int j = 0; j < SHA_DIGEST_LENGTH; j++) {
        sprintf((char *)&hex_hash[j * 2], "%02x", hash[j]);
    }
    hex_hash[SHA_DIGEST_LENGTH * 2] = '\0';
    fprintf(stderr, "Debug: Computed hex hash: %s\n", hex_hash);
    return 0;
}

int write_tree_helper1(char *currentDirectory, unsigned char hash[], long *treeSize, unsigned char *treeContent) {
    fprintf(stderr, "Debug: Entering write_tree_helper1 for directory: %s\n", currentDirectory);

    // Open current working directory
    DIR *wd = opendir(currentDirectory);
    if (wd == NULL) {
        fprintf(stderr, "Error: Could not open current working directory: %s.\n", strerror(errno));
        return 1;
    }

    // A temporary file to gradually build the tree object
    char *tree = (char *)malloc(10);
    if (tree == NULL) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        closedir(wd);
        return 1;
    }
    int size = 0;
    char goingIn[100];
    struct dirent *entry;

    while ((entry = readdir(wd)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 || strcmp(entry->d_name, ".mygit") == 0) {
            fprintf(stderr, "Debug: Skipping entry: %s\n", entry->d_name);
            continue;
        } else if (entry->d_type == DT_REG) {
            fprintf(stderr, "Debug: Processing regular file: %s\n", entry->d_name);
            char *entryPath = (char *)malloc(strlen(currentDirectory) + strlen(entry->d_name) + 2); // Add space for '/' and '\0'
            build_path(currentDirectory, entry->d_name, entryPath);
            FILE *f = fopen(entryPath, "rb");
            if (f == NULL) {
                fprintf(stderr, "Error: Could not open file: %s\n", strerror(errno));
                return 1;
            }
            char *blob;
            int blobSize = create_blob(f, blob);
            fclose(f);
            unsigned char sha1_blob[SHA_DIGEST_LENGTH];
            SHA1((unsigned char *)blob, blobSize, sha1_blob);
            char *path = (char *)malloc(strlen(entry->d_name) + 3);
            build_path(currentDirectory, entry->d_name, path);
            sprintf(goingIn, "%d %s", get_mode(path), entry->d_name);
            char *new_tree =(char *) realloc(tree, size + strlen(goingIn) + 20 + 1);
            if (new_tree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                free(tree); // Free the original memory to avoid leaks
                return 1;
            }
            tree = new_tree; // Update the pointer to the new memory block
            strcat(tree, goingIn);
            strcat(tree, "\0");
            strcat(tree,(char *) sha1_blob);
            size += strlen(goingIn) + 20 + 1;
        } else if (entry->d_type == DT_DIR) {
            fprintf(stderr, "Debug: Processing directory: %s\n", entry->d_name);
            char *subdirectory = (char *)malloc(strlen(entry->d_name) + 3);
            if (subdirectory == NULL) {
                fprintf(stderr, "Error: Could not allocate memory: %s.\n", strerror(errno));
                return 0;
            }
            build_path(currentDirectory, entry->d_name, subdirectory);
            unsigned char hashD[41];
            long n;
            unsigned char *m;
            write_tree_helper1(subdirectory, hashD, &n, m);
            sprintf(goingIn, "%d %s", get_mode(subdirectory), entry->d_name);
            char *new_tree = (char *)realloc(tree, size + strlen(goingIn) + 40 + 1);
            if (new_tree == NULL) {
                fprintf(stderr, "Error: Memory allocation failed.\n");
                free(tree); // Free the original memory to avoid leaks
                return 1;
            }
            tree = new_tree;
            strcat(tree, goingIn);
            strcat(tree, "\0");
            strcat(tree,(char *) hashD);
            size += strlen(goingIn) + 40 + 1;
        }
        sprintf((char *)treeContent, "tree %d \\0%s", size, tree);
        char *sizeString = (char *)malloc(20);
        sprintf(sizeString, "%d", size);
        *treeSize = size + 6;
    }
    fprintf(stderr, "Debug: Exiting write_tree_helper1 for directory: %s\n", currentDirectory);
    return 0;
}

int writeTree(unsigned char *treeContent, unsigned char *hash, long treeSize) {
    fprintf(stderr, "Debug: Entering writeTree function.\n");
    SHA1((unsigned char *)treeContent, strlen((char *)treeContent), hash);
    char hex_hash[SHA_DIGEST_LENGTH * 2 + 1];
    compute_hex_hash((unsigned char *)hex_hash, hash);
    printf("%s", hex_hash);
    uLongf compressedTreesize = compressBound(treeSize);
    unsigned char *compressedTree = (unsigned char *)malloc(compressedTreesize);
    compress(compressedTree, &compressedTreesize, (unsigned char *)treeContent, treeSize);
    // Constructing the new file's path
    char newFilePath[100] = ".mygit/objects/";
    char newDirectory[20];
    sprintf(newDirectory, "%s/%.2s", newFilePath, hex_hash);
    if (mkdir(newDirectory, 0777) == 0) {
        fprintf(stderr, "Debug: Directory created successfully: %s\n", newDirectory);
    } else {
        perror("mkdir failed");
    }
    sprintf(newFilePath, "%s/%.38s", newDirectory, hex_hash + 2);
    fprintf(stderr, "Debug: New file path: %s\n", newFilePath);
    // Writing the new file
    FILE *f1 = fopen(newFilePath, "wb");
    if (f1 == NULL) {
        fprintf(stderr, "Error: Could not create file.\n");
        return 1;
    }
    fwrite(compressedTree, compressedTreesize, 1, f1);
    fclose(f1);
    fprintf(stderr, "Debug: Exiting writeTree function.\n");
    return 0;
}
*/

//#endif
