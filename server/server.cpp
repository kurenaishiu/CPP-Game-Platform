#include<iostream>
#include<sys/socket.h>
#include<arpa/inet.h>
#include<netinet/tcp.h>
#include<unistd.h>
#include<cstring>
#include<sstream>
#include<ctime>
#include<fcntl.h>
#include<vector>
#include <fstream>
using namespace std;
class SERVER{
private:
    int serverfd, new_socketfd;
    sockaddr_in serverSocket;
    fd_set readfds, writefds;
    int send_flag = -1;
    struct CLIENT{
        int sockfd;
        int sned_flag = -1;
        string reply = "";
        string username;
        string password;
        string status;
        CLIENT (string u, string p): username(u), password(p){}
    };
    struct ROOM{
        string room_name, game_type, Public, status, owner, port, another_player="";
        bool isFull = false;
        ROOM(string r, string g, string p, string s, string o, string port):room_name(r), game_type(g), Public(p), status(s), owner(o), port(port){}
    };
    vector<CLIENT>saved_clients;// for already exist player
    vector<pair<int, string>>clients;// for current playing player (fd, reply)
    vector<CLIENT>logged_in_clients;
    vector<ROOM>room_list;
    enum AccountStatus {
        ACCOUNT_DOES_NOT_EXIST, ACCOUNT_EXISTS, PASSWORD_MATCH, PASSWORD_MISMATCH, REPEAT_LOGIN
    };
    AccountStatus check_exist(string username, string password, int mode){
        for (auto it=saved_clients.begin();it!=saved_clients.end();it++){
            if (username==it->username){
                if (mode==0) return ACCOUNT_EXISTS; // account exist
                if (password==it->password){ //try to login
                    for (CLIENT &client : logged_in_clients){
                        if (client.username==username)
                            return REPEAT_LOGIN;
                    }
                    return PASSWORD_MATCH; // username and password match
                }else 
                    return PASSWORD_MISMATCH; // password not match
            }
        }
        return ACCOUNT_DOES_NOT_EXIST; // account does not exist
    }
    string action(string message, int client_sockfd);
    string get_username(int client_sockfd, string status);
    string list_room(int client_sockfd);
    string list_player(int client_sockfd);
    CLIENT* get_client_by_name(string name);
    CLIENT* get_client_by_fd(int sockfd);
    ROOM* get_room_by_name(string name);
    ROOM* get_room_by_owner(string name);
    void erase_room_by_owner(string name);
    void erase_client_by_fd(int sockfd);
    void adjust_clientStatus_by_fd(int sockfd, string status);
    void adjust_roomStatus_by_name(string name, string status);
    void notify_new_status(int client_sockfd);
    void update_CVS(string username, string password);
    void read_saved_client();
public:
    SERVER(int port);
    void running();
    ~SERVER(){
        close(serverfd);
        for (auto fd : clients){
            close(fd.first);
        }
    }
};
int main(){
    SERVER server(30001);
    server.running();
    return 0;
}
void SERVER::read_saved_client(){
    ifstream ff("users.csv");
    string info;
    ff >> info;
    while(ff >> info){
        int ind = info.find(",");
        string name = info.substr(0, ind);
        string password = info.substr(ind+1);
        cout << "reading client: " << name << " " << password << endl;
        saved_clients.emplace_back(CLIENT{name, password});
    }
    ff.close();
}
void SERVER::update_CVS(string username, string password){
    ofstream ff("users.csv", ios::app);
    ff << username << "," << password << "\n";
    ff.close();
}
void SERVER::notify_new_status(int client_sockfd){
    for (CLIENT &client : logged_in_clients){
        if (client.sockfd!=client_sockfd && client.status=="Idle"){
            client.sned_flag = 1;
            client.reply = "new_status";
        }
    }
}
SERVER::CLIENT* SERVER::get_client_by_name(string name){
    for(CLIENT &client : logged_in_clients){
        if (client.username == name)
           return &client;
    }
    return nullptr;
}
SERVER::CLIENT* SERVER::get_client_by_fd(int sockfd){
    for (CLIENT &client : logged_in_clients){
        if (client.sockfd == sockfd)
            return &client;
    }
    return nullptr;
}
SERVER::ROOM* SERVER::get_room_by_name(string name){
    for (ROOM &room : room_list){
        if (room.room_name == name){
            return &room;
        }
    }
    return nullptr;
}
SERVER::ROOM* SERVER::get_room_by_owner(string name){
    for (ROOM &room : room_list){
        if (room.owner == name){
            return &room;
        }
    }
    return nullptr;
}
void SERVER::erase_room_by_owner(string name){
    if (room_list.empty()) return;
    for (auto it =room_list.begin();it!=room_list.end();it++){
        if (it->owner == name){
            room_list.erase(it);
            return;
        }
    }
}
void SERVER::erase_client_by_fd(int sockfd){
    for (auto it=logged_in_clients.begin();it!=logged_in_clients.end();it++){
        if (it->sockfd == sockfd){
            logged_in_clients.erase(it);
            return;
        }
    }   
}
void SERVER::adjust_clientStatus_by_fd(int sockfd, string status){
    for (CLIENT &client : logged_in_clients){
        if (client.sockfd == sockfd){
            client.status = status;
            return;
        }
    }
}
void SERVER::adjust_roomStatus_by_name(string name, string status){
    for (auto it =room_list.begin();it!=room_list.end();it++){
        if (it->owner == name){
            it->status = status;
            return;
        }
    }
}
string SERVER::action(string message, int client_sockfd){
    stringstream ff(message);
    string type, reply = "666";
    ff >> type;
    cout << "recving request [" << type << "]" << endl;
    if (type == "notyify_startGame"){
        ROOM *room = get_room_by_owner(get_client_by_fd(client_sockfd)->username);
        cout << room->another_player << endl;
        CLIENT *client = get_client_by_name(room->another_player);
        client->sned_flag = 1;
        client->reply = "start";
        reply = room->another_player;
    }else if (type == "register"){
        string username, password;
        ff >> username >> password;
        if (check_exist(username, password, 0)==ACCOUNT_EXISTS){
            reply = "Account already exist.";
        }else{
            reply = "You have successfully registered.";
            update_CVS(username, password);
            saved_clients.emplace_back(CLIENT(username, password));
        }
    }else if (type == "login"){
        string username, password;
        ff >> username >> password;
        AccountStatus user = check_exist(username, password, 1);
        if (user == PASSWORD_MATCH){ // name and password all match
            reply = "Log in succeeded! Welcome to lobby.";
            CLIENT client(username, password);
            client.sockfd = client_sockfd;
            client.status = "Idle";
            logged_in_clients.emplace_back(client);
            notify_new_status(client_sockfd);
        }else if (user == PASSWORD_MISMATCH){ // name match password not match
            reply = "Incorrect password.";
        }else if (user == ACCOUNT_DOES_NOT_EXIST){ // Account does not exist
            reply = "Account does not exist. Registe first.";
        }else if (user == REPEAT_LOGIN){ //Repeat login
            reply = "Duplicate login detected. Please log out from your previous session first.";
        }
    }else if (type == "status"){
        reply = list_player(client_sockfd) + list_room(client_sockfd);
    }else if (type == "terminate"){
        reply = "tttt";
    }else if (type == "list_room"){
        reply = list_room(client_sockfd);
    }else if (type == "create_room"){
        string room_name, game_type, room_type, room_port;
        ff >> room_name >> game_type >> room_type >> room_port;
        string username = get_username(client_sockfd, "In room");
        room_list.emplace_back(ROOM(room_name, game_type, room_type, "Waiting", username, room_port));
        if (room_type=="yes") notify_new_status(client_sockfd);
    }else if (type == "list_player"){
        reply = list_player(client_sockfd);
    }else if (type == "invite"){
        string invited_name;
        ff >> invited_name;
        int invitedOne_fd = -1;
        CLIENT *inviter, *invitedOne;
        invitedOne = get_client_by_name(invited_name);
        if (invitedOne == nullptr){
            reply = "Sorry, there are not player named " + invited_name;
            return reply;
        }
        invitedOne_fd = invitedOne->sockfd;
        inviter = get_client_by_fd(client_sockfd);
        if (invitedOne->status != "Idle"){
            reply = "Sorry, " + invited_name + " can not be invited now. Try it later.";
            return reply;
        }
        string invite_msg = "Invi:You are being invited by " + inviter->username + ". Want to join ?";
        invitedOne->sned_flag = 1;
        invitedOne->reply = invite_msg;
        reply = "Invitation send.";
    }else if (type == "reply_invitation"){
        string invite_man, response;
        ff >> invite_man >> response;
        CLIENT *inviteMan = get_client_by_name(invite_man);
        ROOM *room = get_room_by_owner(invite_man);
        if (room!=nullptr && room->isFull==false){
            if (response == "yes"){
                room->isFull = true;
                room->another_player = get_client_by_fd(client_sockfd)->username;
            }
            inviteMan->sned_flag = 1;
            inviteMan->reply = get_client_by_fd(client_sockfd)->username + " say " + response;
            reply = "Your response has been sent to the " + inviteMan->username + ".";
        }else if (room == nullptr){
            reply = "Sorry, " + invite_man + " had closed the room.";
        }else{
            reply = "Deny! This room was already full.";
        }
        
    }else if(type == "join"){
        string room_name, room_owner;
        ff >> room_name;
        ROOM *Room = get_room_by_name(room_name);
        if (Room == nullptr){
            reply = "This room is not exist.";
        }else{ //have this room
            if (Room->status == "In game"){
                reply = "This room can not be joined since it is in game.";
                return reply;
            }
            Room->isFull = true;
            Room->another_player = get_client_by_fd(client_sockfd)->username;
            cout << "Room port: " << Room->port << " set another_player is " << Room->another_player << endl;
            cout << Room->another_player << endl;
            reply = Room->port + " " + Room->owner + " " + Room->game_type;
        }
    }else if (type == "close_room"){
        ROOM *room = get_room_by_owner(get_client_by_fd(client_sockfd)->username);
        if (room->isFull==true){
            CLIENT *client = get_client_by_name(room->another_player);
            string change_owner = "change_owner " + room->room_name + " " + room->game_type + " " + room->Public;
            client->sned_flag = 1;
            client->reply = change_owner;
        }
        erase_room_by_owner(get_client_by_fd(client_sockfd)->username);
        
    }else if (type == "end_game"){
        adjust_clientStatus_by_fd(client_sockfd, "Idle");
    }else if (type == "room_startGame"){
        string room_owner = get_client_by_fd(client_sockfd)->username;
        adjust_roomStatus_by_name(room_owner, "In game");
    }else if (type == "player_startGame"){
        adjust_clientStatus_by_fd(client_sockfd, "In game");
    }else if (type == "logout"){
        notify_new_status(client_sockfd);
        erase_client_by_fd(client_sockfd);
    }else if (type == "change_status"){
        string status;
        ff >> status;
        if (status == "In_room") status = "In room";
        adjust_clientStatus_by_fd(client_sockfd, status);
        notify_new_status(client_sockfd);
    }else if (type == "chat"){
        string chat_content = message.substr(5);
        //ff >> chat_content;
        for (CLIENT &client : logged_in_clients){
            if (client.sockfd!=client_sockfd && client.status == "Idle"){
                client.sned_flag = 1;
                client.reply = "chat:" + get_client_by_fd(client_sockfd)->username + ": " + chat_content;
            }
        }
    }else if (type == "stop_waiting"){
        reply = type;
    }else if (type == "start_game"){
        ROOM *room = get_room_by_owner(get_client_by_fd(client_sockfd)->username);
        if (room->isFull){
            reply = "start_game";
        }else{
            reply = "start_game_deny";
        }
    }else if (type == "join_invitation"){
        string inviteMan;
        ff >> inviteMan;
        ROOM *room = get_room_by_owner(inviteMan);
        reply = room->port + " " + room->owner + " " + room->game_type;
    }else if (type == "upload"){
        string method, gameName;
        ff >> method >> gameName;
        ofstream file;
        if (method == "overwr") file.open("gameFolder/" + gameName + ".cpp", ios::out);
        else file.open("gameFolder/" + gameName + ".cpp", ios::app);
        int firstBlank = message.find(" ");
        int secBlank = message.find(" ", firstBlank+1);
        int thirdBlank = message.find(" ", secBlank+1);
        string line = message.substr(thirdBlank+1);
        file << line;
        file.close();
    }else if (type == "modify_csv"){
        string line = message.substr(message.find(" ")+1);
        string game = line.substr(0, line.find(","));
        string gamePath = "gameFolder/descript.csv";
        ifstream file(gamePath);
        stringstream buffer;
        string lines;
        int i = 0;
        while(getline(file, lines)){
            int firstComma = lines.find(",");
            if (lines.substr(0, firstComma) == game){
                lines = line;
                i++;
            }
            buffer << lines << "\n";
        }
        if (i==0) buffer << line << "\n";
        file.close();
        ofstream ofile(gamePath, ios::trunc);
        ofile << buffer.str();
        ofile.close();
    }else if (type == "list_game"){
        string line;
        ifstream file("gameFolder/descript.csv");
        reply = "";
        while(getline(file, line)){
            reply += line + "\n";
        }
        file.close();
    }else if (type == "download"){
        int firstBlank = message.find(" ");
        int secBlank = message.find(" ", firstBlank +1);
        int line_number = stoi(message.substr(firstBlank+1, secBlank-firstBlank-1));
        string gameName = message.substr(secBlank+1);
        ifstream file("gameFolder/" + gameName + ".cpp");
        for (int i=0;i<=line_number;i++){
            getline(file, reply);
        }
        if (file.eof()) line_number = -1;
        reply = to_string(line_number) + " " + reply + "\n";
        file.close();
    }else if (type == "descript"){
        string gameName;
        ff >> gameName;
        ifstream file("gameFolder/descript.csv");
        while(getline(file, reply)){
            int comma = reply.find(",");
            if (reply.substr(0, comma)==gameName) break;
        }
        file.close();
        
    }

    return reply;
}
string SERVER::get_username(int client_sockfd, string status){
    for (CLIENT &client : logged_in_clients){
        if (client.sockfd == client_sockfd){
            client.status = status;
            return client.username;
        }
    }
    return "";
}
string SERVER::list_room(int client_sockfd){
    string reply = "Game Rooms:\n";
    if (room_list.empty()){
        reply += "No game room available.\n";
    }else{
        int i = 0;
        for (ROOM &room : room_list){
            if (room.Public == "no") continue;
            reply += "Room Name: " + room.room_name + " Game Type: " + room.game_type + " Public: ";
            reply += room.Public + " Status: " + room.status + " Owner: " + room.owner + "\n";
            i++;
        }
        if (i==0) reply += "No public room available.\n";
    }
    return reply;
}
string SERVER::list_player(int client_sockfd){
    string username = get_username(client_sockfd, "Idle");
    string reply = "Online players:\n";
    if (logged_in_clients.size()==1){
        reply += "No other online player available. QQ\n";
    }else{
        for (CLIENT &client : logged_in_clients){
            if (client.username != username){
                reply += "Username: " + client.username + "\t"+"Status: " + client.status + "\n";
            }
        }
    }
    return reply;
}
SERVER::SERVER(int port){
    serverfd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverfd < 0){
        cout << "Created socket error.\n";
        exit(1);
    }
    serverSocket.sin_family = AF_INET;
    serverSocket.sin_addr.s_addr = INADDR_ANY;
    serverSocket.sin_port = htons(port);
    if (bind(serverfd, (sockaddr*)&serverSocket, sizeof(serverSocket)) < 0){
        cout << "Bindind error.\n";
        exit(1);
    }
    if (listen(serverfd, 3) < 0){
        cout << "Listen error.\n";
        exit(1);
    }
    send_flag = false;
    new_socketfd = -1;
    read_saved_client();
    cout << "Server starts up.\n";
    
}
void SERVER::running(){
    int flag = 1;
    setsockopt(serverfd, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(int));
    while(true){
        FD_ZERO(&readfds);
        FD_ZERO(&writefds);
        FD_SET(serverfd, &readfds);
        int maxfd = serverfd;
        for (auto client : clients){
            int client_fd = client.first;
            FD_SET(client_fd, &readfds);
            maxfd = max(maxfd, client_fd);
            FD_SET(client_fd, &writefds);
        }
        int activity = select(maxfd+1, &readfds, &writefds, nullptr, nullptr);
        if (activity<0 && errno==EINTR){
            cout << "Select error.\n";
            continue;
        }
        if (FD_ISSET(serverfd, &readfds)){
            sockaddr_in clientSocket;
            socklen_t client_len = sizeof(clientSocket);
            new_socketfd = accept(serverfd, (sockaddr*)&clientSocket, &client_len);
            setsockopt(new_socketfd, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(int));
            if (new_socketfd >= 0){
                clients.push_back({new_socketfd,""});
                cout << "New connection accept.\n";
            }else{
                cout << "Accept error.\n";
            }
        }
        for (auto it=clients.begin();it!=clients.end();){
            int client_socketfd = it->first;
            if (FD_ISSET(client_socketfd, &readfds)){
                char buf[1024] = {0};
                int n = recv(client_socketfd, buf, sizeof(buf), 0);
                string message;
                if (n > 0){
                    message = string(buf);
                    string reply = action(message, client_socketfd);
                    it->second = reply;
                    send_flag = client_socketfd;
                }else if (n==0){
                    cout << "Client disconnected.\n";
                    string name;
                    if (get_client_by_fd(client_socketfd)){
                        erase_room_by_owner(get_client_by_fd(client_socketfd)->username);
                        erase_client_by_fd(client_socketfd);
                    }
                    close(client_socketfd);
                    it = clients.erase(it);
                   
                    FD_CLR(client_socketfd, &readfds);
                    FD_CLR(client_socketfd, &writefds);
                    notify_new_status(client_socketfd);
                    continue;
                }
            }
            if (send_flag==client_socketfd && FD_ISSET(client_socketfd, &writefds)){
                string reply = it->second;
                cout << "sending to " << client_socketfd << ": " << reply << endl;
                send(client_socketfd, reply.c_str(), reply.size(), 0);
                send_flag = -1;
                it->second = "";
            }

            it++;
        }
        for (CLIENT &client : logged_in_clients){
            if (FD_ISSET(client.sockfd, &writefds) && client.sned_flag > 0){
                string reply = client.reply;
                cout << "sending to " << client.sockfd << ": " << reply << endl;
                send(client.sockfd, reply.c_str(), reply.size(), 0);
                client.sned_flag = -1;
                client.reply = "";
            }
        }
    }
};