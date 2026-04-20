#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <openssl/sha.h>
#include <zlib.h>
#include <errno.h>

#define INFO_SIZE 256
#define CONTENT_SIZE 4096


int bring_author(char *author_info) {
    /*const char *name = getenv("GIT_AUTHOR_NAME");
    if (name == NULL) {
        fprintf(stderr, "Environment variable GIT_AUTHOR_NAME is not set.\n");
        return -1;
    }

    const char *email = getenv("GIT_AUTHOR_EMAIL");
    if (email == NULL) {
        fprintf(stderr, "Environment variable GIT_AUTHOR_EMAIL is not set.\n");
        return -1;
    }

    const char *date = getenv("GIT_AUTHOR_DATE");
    if (date == NULL) {
        fprintf(stderr, "Environment variable GIT_AUTHOR_DATE is not set.\n");
        return -1;
    }*/

    snprintf(author_info, INFO_SIZE, "author %s %s %s", "Elmehdi", "Amgharyelmehdi@gmail.com", "1635186070 +0000");
    fprintf(stderr,"The author section : %s\n",author_info);
    return 0;
}

int bring_committer(char *committer_info) {
    /*const char *name = getenv("GIT_COMMITTER_NAME");
    if (name == NULL) {
        fprintf(stderr, "Environment variable GIT_COMMITTER_NAME is not set.\n");
        return -1;
    }

    const char *email = getenv("GIT_COMMITTER_EMAIL");
    if (email == NULL) {
        fprintf(stderr, "Environment variable GIT_COMMITTER_EMAIL is not set.\n");
        return -1;
    }

    const char *date = getenv("GIT_COMMITTER_DATE");
    if (date == NULL) {
        fprintf(stderr, "Environment variable GIT_COMMITTER_DATE is not set.\n");
        return -1;
    }*/

    snprintf(committer_info, INFO_SIZE, "committer %s %s %s", "phoenix", "phoenix@gmail.com", "1635186070 +0000");
    fprintf(stderr,"The committer section : %s\n",committer_info);
    return 0;
}

int commit_tree(int argc,char * argv[]){
    //Verify entry's validity
    if (argc<5 || argc==6){
        fprintf(stderr,"An argument or an option is missing , use : git commit-tree <tree_hash> -p <parent_commit_hash> [-m <message>]\n");
        return -1;
    }
    if (argc==5){
        unsigned char * tree_hash=argv[2];
        unsigned char * parent_commit_hash=argv[4];
        char author[INFO_SIZE];
        char committer[INFO_SIZE];
        char commit_content[CONTENT_SIZE];
        bring_author(author);
        bring_committer(committer);
        sprintf(commit_content,"tree %s\nparent %s\n%s\n%s",tree_hash,parent_commit_hash,author,committer);
        int size=strlen(commit_content);
        char header[20];
        sprintf(header,"commit %d",size);
        fprintf(stderr,"Header : %s\n",header);
        fprintf(stderr"Content : %s\n",commit_content);
        char commit[size+strlen(header)+1];
        memcpy(commit,header,strlen(header)+1);
        memcpy(commit+strlen(header)+2,commit_content,size);
        size+=strlen(header)+2;
        fprintf(stderr,"commit file : %s\n",commit);
        unsigned char hash[SHA_DIGEST_LENGTH];
        unsigned char hex_hash[SHA_DIGEST_LENGTH*2];
        SHA1((unsigned char *)commit,size,hash);
        compute_hex_hash(hex_hash,hash);
        printf("%s\n",hex_hash);
        uLongf compressedCommitsize = compressBound(size);
        unsigned char *compressedCommit = (unsigned char *)malloc(compressedCommitsize);
        compress(compressedCommit, &compressedCommitsize, commit, size);
        // Constructing the new file's path
        char newFilePath[100] = ".git/objects/";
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
        fwrite(compressedCommit, compressedCommitsize, 1, f1);
        fclose(f1);
        fprintf(stderr, "Debug: Exiting commit_tree function.\n");
        return 0;
        }
        else if (argc == 7){
        unsigned char * tree_hash=argv[2];
        unsigned char * parent_commit_hash=argv[4];
        char * msg=argv[6];
        char author[INFO_SIZE];
        char committer[INFO_SIZE];
        char commit_content[CONTENT_SIZE];
        bring_author(author);
        bring_committer(committer);
        sprintf(commit_content,"tree %s\nparent %s\n%s\n%s\n%s",tree_hash,parent_commit_hash,author,committer,msg);
        int size=strlen(commit_content);
        char header[20];
        sprintf(header,"commit %d",size);
        char commit[size+strlen(header)+1];
        memcpy(commit,header,strlen(header)+1);
        memcpy(commit+strlen(header)+2,commit_content,size);
        size+=strlen(header)+2;
        unsigned char hash[SHA_DIGEST_LENGTH];
        unsigned char hex_hash[SHA_DIGEST_LENGTH*2];
        SHA1((unsigned char *)commit,size,hash);
        compute_hex_hash(hex_hash,hash);
        printf("%s\n",hex_hash);
        uLongf compressedCommitsize = compressBound(size);
        unsigned char *compressedCommit = (unsigned char *)malloc(compressedCommitsize);
        compress(compressedCommit, &compressedCommitsize, commit, size);
        // Constructing the new file's path
        char newFilePath[100] = ".git/objects/";
        char newDirectory[20];
        sprintf(newDirectory, "%s%.2s", newFilePath, hex_hash);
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
        fwrite(compressedCommit, compressedCommitsize, 1, f1);
        fclose(f1);
        fprintf(stderr, "Debug: Exiting commit Tree function.\n");
        return 0;
        }