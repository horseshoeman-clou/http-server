#include<sys/socket.h>
#include<cstdio>
#include<cstdlib>
#include<netinet/in.h>
#include<cstring>
#include<unistd.h>
#include<iostream>

int main(){

	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	
	if( sockfd == -1){

		perror("socket");
		exit(1);

	}
	else{
		std::cout<<sockfd<<'\n';
	}

	sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	
	addr.sin_family = AF_INET;
	addr.sin_port = htons(8080);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);

	if(bind( sockfd, (struct sockaddr *)&addr, sizeof(addr)) == -1){

		perror("bind");
		exit(1);
		
	}

	if( listen( sockfd, 10) == -1){

		perror("listen");
		exit(1);
	}

	sockaddr_in client_addr;


	while(1){

		socklen_t client_len = sizeof(client_addr);


		int clientfd = accept( sockfd, (struct sockaddr *)&client_addr, &client_len);

		if( clientfd == -1){
		
			perror("accept");
			continue;
		}
		else{
			std::cout<<"client connected\n"<<clientfd<<std::endl;
		}

		char buf[4096];

		ssize_t n = read(clientfd, buf, sizeof(buf));

		if( n > 0 ){
			
			std::cout.write(buf, n);
		}

		std::string response = "HTTP/1.1 200 OK\r\n\r\nHello";

		ssize_t writesize = write( clientfd, response.data(), response.size());

		if( writesize == -1){
			
			perror("write");
		}else
			std::cout<<writesize<<std::endl;

		close(clientfd);
	}
}
