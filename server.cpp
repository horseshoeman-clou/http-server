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
#include<cctype>
#include<iostream>

struct TokenizedRequests{

	std::string method,path,version;
};

bool parserequest( const std::string& request, TokenizedRequests &s){

			
	auto pos = request.find("\r\n");

	if( pos != std::string::npos){

		std::string line = request.substr(0,pos);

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

	return false;
}


std::string make_response(const std::string& status, const std::string& contentType, const std::string& body, const bool close_connection){
	
	std::string result = "HTTP/1.1 " + status + "\r\n"
			+ "Content-Length: " + std::to_string(body.size()) + "\r\n"
			+ "Content-Type: " + contentType + "\r\n";

	if(close_connection)	result += "Connection: close\r\n";

	 result += "\r\n";
	result += body;

	return result;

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

		std::string pending = "";
		
		while(true){
			std::string request = "";
			char buf[4096];
			ssize_t n = 0;

			while( pending.find("\r\n\r\n") == std::string::npos){

				n = read(clientfd, buf, sizeof(buf));

				if( n <= 0){
					close(clientfd);
		
					if( n < 0) perror("read");

					return;
				}

				pending.append(buf, n);

				if(pending.size() > 8*1024 ){

					close(clientfd);
					return;
			}

			}			
		
			auto pos = pending.find("\r\n\r\n");
			request.append(pending.substr(0, pos + 4));
			pending.erase(0, pos+4 );
		
			TokenizedRequests tr;
			std::string body;
			std::string response;
			bool keepgoing = true;
	
			if(parserequest(request, tr)){	
		
				std::string lower = request;

				for(char& c : lower){
					c = std::tolower(static_cast<unsigned char>(c));
				}

				if(lower.find("connection: close") != std::string::npos || lower.find("connection:close") != std::string::npos || tr.version == "HTTP/1.0" || tr.method != "GET") keepgoing = false;	

				std::string filename;

				if(tr.path == "/") filename = "www/index.html";
				else if(tr.path == "/about") filename = "www/about.html";

				if(readfile(filename, body)) response = make_response("200 OK","text/html", body, !keepgoing);
				else response = make_response("404 Not Found","text/plain", "Not found",!keepgoing);
	
			}else{

				keepgoing = false;
				response = make_response("400 Bad Request","text/plain", "Bad request",!keepgoing);
		
			}	

			ssize_t writesize = write( clientfd, response.data(), response.size());

			if( 
writesize == -1 ){
				
				perror("write");
				break;

			}

			if(!keepgoing) break;
		}

		close(clientfd);
}

int main(){

	signal(SIGPIPE, SIG_IGN);

	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	
	if( sockfd == -1){

		perror("socket");
		exit(1);

	}
	else{
		std::cout<<"Listening on port 8080\n";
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

		std::thread(handleclient, clientfd).detach();
	}
}
