#include<sys/socket.h>
#include<cstdio>
#include<cstdlib>
#include<netinet/in.h>
#include<cstring>
#include<unistd.h>
#include<string>
#include<vector>
#include<sstream>
#include<fstream>
#include<thread>
#include<csignal>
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

				s.method = tokens[0] ;	
				s.path = tokens[1] ;
				s.version = tokens[2] ;
			
			return true;
			}
		}
	}
	return false;
}


std::string make_response(const std::string& status, const std::string& contentType, const std::string& body){

	return "HTTP/1.1 " + status + "\r\n" 
		+ "Content-Length: " + std::to_string(body.size()) + "\r\n"
		+ "Content-Type: " + contentType + "\r\n"
		+ "Connection: close\r\n"
		+ "\r\n"
		+ body;
}

bool readfile(const std::string& filename, std::string& body){

	std::ifstream ifs(filename, std::ios::binary);

	if(!ifs) return false;

	std::ostringstream oss;
	oss << ifs.rdbuf();

	body = oss.str();

	return true;

}

void handleclient(int clientfd){

		char buf[4096];
		ssize_t n = read(clientfd, buf, sizeof(buf));

		if( n > 0 ){
			
			std::cout.write(buf, n);

		}else{
			close(clientfd);

			if( n < 0) perror("read");

			return;
		}

		TokenizedRequests tr;
		std::string body;
		std::string response;
	
		if(parserequest(buf, n, tr)){	
			
			std::string filename;

			if(tr.path == "/") filename = "www/index.html";
			else if(tr.path == "/about") filename = "www/about.html";

			if(readfile(filename, body)) response = make_response("200 OK","text/html", body);
			else response = make_response("404 Not Found","text/plain", "Not found");
	
		}else{

			response = make_response("400 Bad Request","text/plain", "Bad request");


		}	

		ssize_t writesize = write( clientfd, response.data(), response.size());

		if( writesize == -1){
			
			perror("write");

		}else
			std::cout<<writesize<<std::endl;

		close(clientfd);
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


	if( listen( sockfd, SOMAXCONN) == -1){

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

		std::thread(handleclient, clientfd).detach();
	}
}
