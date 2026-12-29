#include<sys/socket.h>
#include<cstdio>
#include<cstdlib>
#include<netinet/in.h>
#include<cstring>
#include<unistd.h>
#include<string>
#include<vector>
#include<sstream>
#include<iostream>

struct TokenizedRequests{

	std::string method,path,version;
};

bool parserequest( const char buf[], ssize_t n, TokenizedRequests &s){

	if(n > 0){
		
		std::string str( buf, n);

		auto pos = str.find("\r\n");

		if( pos != std::string::npos){

			std::string line = str.substr(0,pos);

			std::istringstream iss(line);	
			std::vector<std::string> tokens;
			std::string token;
	
			while(iss >> token){

				tokens.push_back(token);
			}

			if(tokens.size() == 3){

				std::cout<<"\n3 tokens available\n";

				s.method = tokens[0] ;	
				s.path = tokens[1] ;
				s.version = tokens[2] ;
			
			return true;
			}
		}
	}
	return false;
}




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

	if(bind( sockfd, reinterpret_cast<struct sockaddr *>( &addr), sizeof(addr)) == -1){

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

		int clientfd = accept( sockfd, reinterpret_cast<struct sockaddr *>(&client_addr), &client_len);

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

		}else
			continue;

		TokenizedRequests tr;
		std::string response;

		if(parserequest(buf, n, tr)){

			response = "HTTP/1.1 200 OK\r\n\r\nHello";

			std::cout<<tr.method<<'\n'<<tr.path<<'\n'<<tr.version<<'\n';			
		}else{
			response = "HTTP/1.1 400 Bad Request\r\n\r\nHello";
		}

		

		

		ssize_t writesize = write( clientfd, response.data(), response.size());

		if( writesize == -1){
			
			perror("write");

		}else
			std::cout<<writesize<<std::endl;

		close(clientfd);
	}
}
