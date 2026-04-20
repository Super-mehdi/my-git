#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <curl/curl.h>
#include <netdb.h>
#include <arpa/inet.h>

int parse(char * url_string, char *dmn_pth[]){
    CURLU *url;//A structure to hold the url components
    CURLUcode uc;
    curl_global_init(CURL_GLOBAL_DEFAULT);//Essential to use to curl.h functions
    //Initialize the surl handle
    url=curl_url();
    //Set the url string
    uc=curl_url_set(url,CURLUPART_URL,url_string,0);
    if (uc){
        fprintf(stderr,"ERROR SETTING URL\n");
        return 1;
    }
    //Extracting the domaine name and the path to the git repo we want to clone
    curl_url_get(url,CURLUPART_HOST,dmn_pth,0);
    curl_url_get(url,CURLUPART_PATH,dmn_pth+1,0);
    //Verify the extracion
    fprintf(stderr,"Domaine : %s\n",dmn_pth[0]);
    fprintf(stderr,"Path : %s\n",dmn_pth[1]);
    //Clean up the environement
    curl_url_cleanup(url);
    curl_global_cleanup();
    return 0;
}

int to_ip(char * domain, char * output_ip){
    struct addrinfo hints = {0}, *res;
    hints.ai_family = AF_UNSPEC;
    if (getaddrinfo(domain, NULL, &hints, &res) != 0) {
        printf("Failed to resolve domain.\n");
        return 1;
    }
    inet_ntop(res->ai_family, res->ai_addr->sa_data, output_ip, INET6_ADDRSTRLEN);
    printf("IP: %s\n", output_ip);
    freeaddrinfo(res);
    return 0;
}

int main(void) {
      char * url="https://github.com/";
      char * dmn_path[2];
      if (!parse(url,dmn_path)){
            fprintf(stderr,"The parsing went successfully!\n");
      }
      char output_ip[INET6_ADDRSTRLEN];
      if (!to_ip(dmn_path[0],output_ip)){
            fprintf(stderr,"The ip address extraction went successfully!\n");
      }
      return 0;
}
